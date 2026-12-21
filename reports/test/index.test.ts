import { exports } from "cloudflare:workers";
import { describe, expect, it } from "vitest";

const post = (body: unknown) =>
	exports.default.fetch("https://x/report", { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(body) });

describe("reports", () => {
	it("stores a report", async () => {
		const r = await post({ report: "RazerMac 3.3 test report", model: "Viper Mini", checks: { dpi: "yes", bogus: "x" }, notes: "works" });
		expect(r.status).toBe(200);
		expect(r.headers.get("Access-Control-Allow-Origin")).toBe("https://razermac.avi-agent-hub.workers.dev");
	});
	it("rejects empty reports", async () => {
		expect((await post({ model: "x" })).status).toBe(400);
	});
	it("rejects bad JSON and other paths", async () => {
		const bad = await exports.default.fetch("https://x/report", { method: "POST", body: "nope" });
		expect(bad.status).toBe(400);
		expect((await exports.default.fetch("https://x/")).status).toBe(404);
	});
	it("answers the browser's CORS check", async () => {
		expect((await exports.default.fetch("https://x/report", { method: "OPTIONS" })).status).toBe(204);
	});
});
