import { bindings, defineConfig } from "cf/config";
import * as entrypoint from "./src/index.ts" with { type: "cf-worker" };

// Receives tester reports from the RazerMac site and keeps them in a private D1 database.
export default defineConfig({
	worker: {
		name: "razermac-reports",
		compatibilityDate: "2026-12-08",
		entrypoint,
		env: {
			DB: bindings.d1({ name: "razermac-reports" }),
			SITE: bindings.text("https://razermac.avi-agent-hub.workers.dev"),
		},
	},
});
