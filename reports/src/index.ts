import { env } from "cloudflare:workers";

// POST /report: one tester report from the RazerMac testers page. Stored as-is; nothing is shown back publicly.
const LIMITS = { report: 20000, model: 120, notes: 4000, contact: 200 };
const CHECKS = ["opened", "found", "dpi", "polling", "lighting", "buttons", "battery"];

function cors(res: Response): Response {
	res.headers.set("Access-Control-Allow-Origin", env.SITE);
	res.headers.set("Access-Control-Allow-Methods", "POST, OPTIONS");
	res.headers.set("Access-Control-Allow-Headers", "Content-Type");
	return res;
}
const reply = (status: number, body: object) => cors(Response.json(body, { status }));

let ready = false;
async function setup() {
	if (ready) return;
	await env.DB.prepare(
		`CREATE TABLE IF NOT EXISTS reports (
			id INTEGER PRIMARY KEY AUTOINCREMENT, at TEXT NOT NULL, model TEXT, checks TEXT, report TEXT, notes TEXT, contact TEXT)`,
	).run();
	ready = true;
}

const text = (v: unknown, max: number) => (typeof v === "string" ? v.slice(0, max).trim() : "");

export default {
	async fetch(request: Request): Promise<Response> {
		const url = new URL(request.url);
		if (request.method === "OPTIONS") return cors(new Response(null, { status: 204 }));
		if (url.pathname !== "/report" || request.method !== "POST") return reply(404, { error: "not found" });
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

		await setup();
		await env.DB.prepare("INSERT INTO reports (at, model, checks, report, notes, contact) VALUES (?, ?, ?, ?, ?, ?)")
			.bind(new Date().toISOString(), text(body.model, LIMITS.model), JSON.stringify(checks), report, notes, text(body.contact, LIMITS.contact))
			.run();
		return reply(200, { ok: true });
	},
} satisfies ExportedHandler;
