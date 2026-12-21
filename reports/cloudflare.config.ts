import { bindings, defineConfig } from "cf/config";
import * as entrypoint from "./src/index.ts" with { type: "cf-worker" };

// The invite-only testers page: page, downloads and feedback form, all behind a personal code.
export default defineConfig({
	worker: {
		name: "razermac-reports",
		compatibilityDate: "2026-12-08",
		entrypoint,
		// Every request goes through the code check before any file in public/ is served.
		assets: { runWorkerFirst: true, htmlHandling: "none" },
		env: {
			DB: bindings.d1({ name: "razermac-reports" }),
			ASSETS: bindings.assets(),
			// Discord webhook for the phone alert. Set it with ./set-alert.sh before deploying.
			ALERT_WEBHOOK: bindings.secret(),
		},
	},
});
