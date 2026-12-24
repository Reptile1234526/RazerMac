import { exports } from "cloudflare:workers";
import { describe, expect, it } from "vitest";
import { network } from "../src/index.ts";

const Safari = "Mozilla/5.0 (Macintosh) AppleWebKit/605 Safari/605";
const ask = (path: string, init: RequestInit & { headers?: Record<string, string> } = {}) =>
	exports.default.fetch("https://x" + path, { ...init, headers: { "User-Agent": Safari, ...init.headers } });
const from = (ip: string) => ({ headers: { "CF-Connecting-IP": ip } });
const total = async () => ((await (await ask("/api/downloads")).json()) as { downloads: number }).downloads;
const get = async (path: string, init?: Parameters<typeof ask>[1]) => {
	const r = await ask(path, init);
	await r.arrayBuffer();
	await new Promise((f) => setTimeout(f, 30));
	return r;
};

describe("download counter", () => {
	it("counts app downloads and nothing else", async () => {
		expect(await total()).toBe(0);
		const r = await get("/download/App-1.dmg");
		expect([r.status, r.headers.get("Cache-Control")]).toEqual([200, "no-store"]);
		expect(await total()).toBe(1);
		await get("/download/App-1.dmg", { method: "HEAD" });
		await get("/download/App-1.dmg", { headers: { "User-Agent": "Googlebot/2.1" } });
		await get("/download/App-1.dmg", { headers: { Range: "bytes=2-" } });
		await get("/download/App-1-source.zip");
		expect((await get("/download/Missing.dmg")).status).toBe(404);
		expect((await get("/api/downloads", { method: "POST" })).status).toBe(405);
		expect(await total()).toBe(1);
	});
	it("doesn't lose any when many arrive at once", async () => {
		const before = await total();
		await Promise.all(Array.from({ length: 25 }, (_, i) => get("/download/App-1.dmg", from("10.0.0." + i))));
		expect(await total()).toBe(before + 25);
	});
	it("counts each person once", async () => {
		const before = await total();
		await Promise.all(Array.from({ length: 10 }, () => get("/download/App-1.dmg", from("10.1.0.1"))));
		expect((await get("/download/App-1.dmg", from("10.1.0.1"))).status).toBe(200);
		expect(await total()).toBe(before + 1);
		await get("/download/App-1.dmg", from("2001:db8:1:2:aaaa::1"));
		await get("/download/App-1.dmg", from("2001:db8:1:2:bbbb::9"));
		expect(await total()).toBe(before + 2);
		await get("/download/App-1.dmg", from("2001:db8:1:3::1"));
		expect(await total()).toBe(before + 3);
		expect(network("2001:0db8::1")).toBe("2001:db8:0:0");
	});
	it("tells open pages straight away", async () => {
		const r = await ask("/api/downloads", { headers: { Upgrade: "websocket" } });
		expect(r.status).toBe(101);
		const got: string[] = [];
		r.webSocket!.accept();
		r.webSocket!.addEventListener("message", (e) => got.push(String(e.data)));
		const before = await total();
		await get("/download/App-1.dmg", from("10.2.0.1"));
		await get("/download/App-1.dmg", from("10.2.0.1"));
		await new Promise((f) => setTimeout(f, 50));
		expect(got).toEqual([String(before), String(before + 1)]);
		r.webSocket!.close();
	});
});
