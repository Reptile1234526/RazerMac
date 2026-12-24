import { DurableObject, env, waitUntil } from "cloudflare:workers";

/** One shared number, going up once per person. Open pages hold a WebSocket and get the new total the moment it changes. */
export class Downloads extends DurableObject {
	constructor(ctx: DurableObjectState, e: Cloudflare.Env) {
		super(ctx, e);
		ctx.storage.sql.exec("CREATE TABLE IF NOT EXISTS total (id INTEGER PRIMARY KEY CHECK (id = 1), n INTEGER NOT NULL)");
		ctx.storage.sql.exec("INSERT OR IGNORE INTO total VALUES (1, 0)");
		// Who has been counted: a keyed hash of the internet address, never the address itself.
		ctx.storage.sql.exec("CREATE TABLE IF NOT EXISTS people (hash TEXT PRIMARY KEY) WITHOUT ROWID");
		ctx.storage.sql.exec("CREATE TABLE IF NOT EXISTS secret (id INTEGER PRIMARY KEY CHECK (id = 1), k BLOB NOT NULL)");
		ctx.storage.sql.exec("INSERT OR IGNORE INTO secret VALUES (1, randomblob(32))");
		// Answered without waking the object, so idle visitors cost nothing.
		ctx.setWebSocketAutoResponse(new WebSocketRequestResponsePair("ping", "pong"));
	}
	total(): number {
		return this.ctx.storage.sql.exec<{ n: number }>("SELECT n FROM total").one().n;
	}
	async add(ip: string): Promise<number> {
		const { k } = this.ctx.storage.sql.exec<{ k: ArrayBuffer }>("SELECT k FROM secret").one();
		const key = await crypto.subtle.importKey("raw", k, { name: "HMAC", hash: "SHA-256" }, false, ["sign"]);
		const mac = await crypto.subtle.sign("HMAC", key, new TextEncoder().encode(network(ip)));
		const hash = Array.from(new Uint8Array(mac), (b) => b.toString(16).padStart(2, "0")).join("");
		// No waiting from here on, so two downloads at once can't both count.
		if (!this.ctx.storage.sql.exec("INSERT OR IGNORE INTO people VALUES (?) RETURNING hash", hash).toArray().length) return this.total();
		const { n } = this.ctx.storage.sql.exec<{ n: number }>("UPDATE total SET n = n + 1 RETURNING n").one();
		for (const ws of this.ctx.getWebSockets()) {
			try {
				ws.send(String(n));
			} catch {
				// That page has just gone away.
			}
		}
		return n;
	}
	async fetch(): Promise<Response> {
		const { 0: client, 1: server } = new WebSocketPair();
		this.ctx.acceptWebSocket(server);
		server.send(String(this.total()));
		return new Response(null, { status: 101, webSocket: client });
	}
	webSocketClose(ws: WebSocket, code: number) {
		try {
			ws.close(code === 1005 || code === 1006 ? 1000 : code);
		} catch {
			// Already closed.
		}
	}
}

/** One home: an IPv4 address, or the first half of an IPv6 one (the rest changes often on the same computer). */
export function network(ip: string): string {
	if (!ip.includes(":")) return ip;
	const [head = "", tail] = ip.toLowerCase().split("::");
	const a = head ? head.split(":") : [];
	const b = tail ? tail.split(":") : [];
	const all = tail === undefined ? a : [...a, ...Array<string>(Math.max(0, 8 - a.length - b.length)).fill("0"), ...b];
	return all.slice(0, 4).map((x) => x.replace(/^0+(?=.)/, "")).join(":");
}

const BOT = /bot|crawl|spider|slurp|preview|facebookexternalhit|embed|monitor|headless/i;

/** Counts a person starting a download of the app: not checks, link previews, search engines or the later pieces of one download. */
export function counts(req: Request): boolean {
	const range = req.headers.get("Range");
	return req.method === "GET" && new URL(req.url).pathname.endsWith(".dmg") && (!range || /^bytes=0-/.test(range)) && !BOT.test(req.headers.get("User-Agent") ?? "");
}

const counter = () => env.DOWNLOADS.get(env.DOWNLOADS.idFromName("all"));

export default {
	async fetch(req: Request): Promise<Response> {
		const { pathname } = new URL(req.url);
		if (pathname === "/api/downloads") {
			if (req.method !== "GET") return new Response("Method not allowed", { status: 405 });
			if (req.headers.get("Upgrade")?.toLowerCase() === "websocket") return counter().fetch(req);
			return Response.json({ downloads: await counter().total() }, { headers: { "Cache-Control": "no-store" } });
		}
		const res = await env.ASSETS.fetch(req);
		if (!pathname.startsWith("/download/") || !(res.status === 200 || res.status === 206)) return res;
		// The count must never hold up or break a download.
		if (counts(req)) waitUntil(counter().add(req.headers.get("CF-Connecting-IP") ?? "").then(() => {}, () => console.error("count failed")));
		const out = new Response(res.body, res);
		out.headers.set("Cache-Control", "no-store"); // so a repeat download reaches the counter
		return out;
	},
};
