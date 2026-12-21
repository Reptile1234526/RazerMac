import { env, waitUntil } from "cloudflare:workers";

// Everything lives under /t/<invite code>/. Without a code that exists and is switched on, nothing is served.
const LIMITS = { report: 20000, model: 120, notes: 4000, contact: 200 };
const CHECKS = ["opened", "found", "dpi", "polling", "lighting", "buttons", "battery"];
const FILES: Record<string, string> = {
	"": "/testers.html",
	"icon.png": "/icon.png",
	"favicon.png": "/favicon.png",
	"mice.json": "/mice.json",
	"files/RazerMac-3.4.dmg": "/files/RazerMac-3.4.dmg",
	"files/RazerMac-3.4-source.zip": "/files/RazerMac-3.4-source.zip",
};

let ready = false;
export async function setup() {
	if (ready) return;
	await env.DB.batch([
		env.DB.prepare(`CREATE TABLE IF NOT EXISTS invites (code TEXT PRIMARY KEY, name TEXT NOT NULL, created TEXT NOT NULL, off INTEGER NOT NULL DEFAULT 0)`),
		env.DB.prepare(
			`CREATE TABLE IF NOT EXISTS reports (
				id INTEGER PRIMARY KEY AUTOINCREMENT, at TEXT NOT NULL, model TEXT, checks TEXT, report TEXT, notes TEXT, contact TEXT)`,
		),
	]);
	// The table may predate invite codes.
	const cols = await env.DB.prepare("SELECT name FROM pragma_table_info('reports')").all<{ name: string }>();
	if (!cols.results.some((c) => c.name === "invite")) await env.DB.prepare("ALTER TABLE reports ADD COLUMN invite TEXT").run();
	ready = true;
}

const PRIVATE = { "Cache-Control": "private, no-store", "X-Robots-Tag": "noindex, nofollow", "Referrer-Policy": "no-referrer" };
const reply = (status: number, body: object) => Response.json(body, { status, headers: PRIVATE });
const notFound = () => new Response("Not found. If you were invited to test, check that you copied your whole link.", { status: 404, headers: PRIVATE });
const text = (v: unknown, max: number) => (typeof v === "string" ? v.slice(0, max).trim() : "");

/** The phone alert: who, which mouse, what worked. Notes and contact details stay in the database. */
export function alertText(invite: string, model: string, checks: Record<string, string>): string {
	const list = (v: string) => CHECKS.filter((k) => checks[k] === v).join(", ");
	const lines = [`New RazerMac test from ${invite}: ${model || "mouse not given"}`];
	if (list("yes")) lines.push(`Worked: ${list("yes")}`);
	if (list("no")) lines.push(`Didn't work: ${list("no")}`);
	return lines.join("\n");
}

/** Sends the alert to Discord. The report is already saved, so a failed alert is only logged. */
async function alertOwner(content: string) {
	const hook = (env as { ALERT_WEBHOOK?: string }).ALERT_WEBHOOK;
	if (!hook) return;
	try {
		const res = await fetch(hook, {
			method: "POST",
			headers: { "Content-Type": "application/json" },
			body: JSON.stringify({ content, allowed_mentions: { parse: [] } }),
		});
		if (!res.ok) console.error("alert failed", res.status);
	} catch {
		console.error("alert failed: no connection");
	}
}

async function saveReport(request: Request, invite: string): Promise<Response> {
	if (Number(request.headers.get("Content-Length") ?? 0) > 40000) return reply(413, { error: "too large" });
	let body: Record<string, unknown>;
	try {
		body = await request.json();
	} catch {
		return reply(400, { error: "send JSON" });
	}
	const report = text(body.report, LIMITS.report), notes = text(body.notes, LIMITS.notes);
	if (!report && !notes) return reply(400, { error: "paste the test report or write a note" });
	const checks: Record<string, string> = {};
	const given = (body.checks ?? {}) as Record<string, unknown>;
	for (const k of CHECKS) if (["yes", "no", "n/a"].includes(String(given[k]))) checks[k] = String(given[k]);
	await env.DB.prepare("INSERT INTO reports (at, model, checks, report, notes, contact, invite) VALUES (?, ?, ?, ?, ?, ?, ?)")
		.bind(new Date().toISOString(), text(body.model, LIMITS.model), JSON.stringify(checks), report, notes, text(body.contact, LIMITS.contact), invite)
		.run();
	waitUntil(alertOwner(alertText(invite, text(body.model, LIMITS.model), checks)));
	return reply(200, { ok: true });
}

export default {
	async fetch(request: Request): Promise<Response> {
		const url = new URL(request.url);
		const m = url.pathname.match(/^\/t\/([a-z0-9]{12})(\/.*)?$/);
		if (!m) return notFound();
		const [, code, rest] = m;
		await setup();
		const invite = await env.DB.prepare("SELECT name FROM invites WHERE code = ? AND off = 0").bind(code).first<{ name: string }>();
		if (!invite) return notFound();
		if (rest === undefined) return Response.redirect(`${url.origin}/t/${code}/`, 302); // relative links need the slash
		const path = rest.slice(1);
		if (path === "report" && request.method === "POST") return saveReport(request, invite.name);
		if (request.method !== "GET" && request.method !== "HEAD") return notFound();
		const file = Object.hasOwn(FILES, path) ? FILES[path] : undefined;
		if (!file) return notFound();
		const asset = await env.ASSETS.fetch(new URL(file, url.origin));
		const res = new Response(asset.body, asset);
		for (const [k, v] of Object.entries(PRIVATE)) res.headers.set(k, v);
		return res;
	},
} satisfies ExportedHandler;
