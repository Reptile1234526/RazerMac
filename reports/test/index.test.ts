import { env, exports } from "cloudflare:workers";
import { beforeAll, describe, expect, it } from "vitest";
import { alertText, setup } from "../src/index";

const get = (path: string) => exports.default.fetch("https://x" + path, { redirect: "manual" });
const post = (path: string, body: unknown) =>
	exports.default.fetch("https://x" + path, { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(body) });
const good = "/t/aaaaaaaaaaaa", off = "/t/bbbbbbbbbbbb";

beforeAll(async () => {
	await setup();
	await env.DB.prepare("INSERT OR REPLACE INTO invites (code, name, created, off) VALUES ('aaaaaaaaaaaa','friend','2026-12-21',0), ('bbbbbbbbbbbb','leaked','2026-12-21',1)").run();
});

describe("alerts", () => {
	it("says who, which mouse and what worked", () => {
		expect(alertText("sam", "Naga X", { dpi: "yes", lighting: "no", battery: "n/a" })).toBe("New RazerMac test from sam: Naga X\nWorked: dpi\nDidn't work: lighting");
		expect(alertText("sam", "", {})).toBe("New RazerMac test from sam: mouse not given");
	});
});

describe("invite codes", () => {
	it("serves the page and files with a good code", async () => {
		for (const p of ["/", "/icon.png", "/mice.json", "/files/RazerMac-3.4.dmg", "/files/RazerMac-3.4-source.zip"]) {
			const r = await get(good + p);
			expect([p, r.status]).toEqual([p, 200]);
			expect(r.headers.get("Cache-Control")).toContain("no-store");
			await r.body?.cancel();
		}
		expect((await get(good)).status).toBe(302);
	});
	it("serves nothing without one", async () => {
		for (const p of ["/", "/testers.html", "/files/RazerMac-3.4.dmg", "/mice.json", off + "/", off + "/files/RazerMac-3.4.dmg", "/t/cccccccccccc/", good + "/testers.html"])
			expect([p, (await get(p)).status]).toEqual([p, 404]);
		expect((await post(off + "/report", { notes: "x" })).status).toBe(404);
	});
	it("records which invite sent a report", async () => {
		expect((await post(good + "/report", { notes: "works", invite: "someone else" })).status).toBe(200);
		const row = await env.DB.prepare("SELECT invite FROM reports ORDER BY id DESC").first<{ invite: string }>();
		expect(row?.invite).toBe("friend");
		expect((await post(good + "/report", { model: "x" })).status).toBe(400);
	});
});
