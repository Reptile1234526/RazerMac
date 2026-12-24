import { bindings, defineConfig, exports } from "cf/config";
import * as entrypoint from "./src/index.ts" with { type: "cf-worker" };

// The public website, with a live count of downloads.
export default defineConfig({
	worker: {
		name: "razermac",
		compatibilityDate: "2026-12-08",
		entrypoint,
		// Pages and images are served directly; only downloads and the counter run code.
		assets: { runWorkerFirst: ["/download/*", "/api/*"] },
		exports: { Downloads: exports.durableObject({ storage: "sqlite" }) },
		env: {
			ASSETS: bindings.assets(),
			DOWNLOADS: bindings.durableObject({ worker: "razermac", exportName: "Downloads" }),
		},
	},
});
