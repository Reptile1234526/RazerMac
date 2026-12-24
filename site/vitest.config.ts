import { cloudflareTest } from "@cloudflare/vitest-plugin";
import { defineConfig } from "vite-plus";

export default defineConfig({
	// The test runner doesn't pick up public/ by itself.
	plugins: [cloudflareTest({ config: true, miniflare: { assets: { directory: "./test/public", binding: "ASSETS", routerConfig: { invoke_user_worker_ahead_of_assets: true, has_user_worker: true } } } })],
});
