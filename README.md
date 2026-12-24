# RazerMac

Mouse settings for Razer mice on Mac.

**Download: https://razermac.avi-agent-hub.workers.dev** (free, macOS 14 or later, Apple silicon and Intel)

![RazerMac's button settings for a Viper Mini](site/public/img/Buttons.jpg)

A Mac app for Razer mice: DPI stages, polling rate, lighting for every lit area, battery and sleep settings,
scroll wheel modes, profiles, a menu bar icon and an on-screen DPI indicator.

It runs OpenRazer's own driver code (see `Sources/COpenRazer`), so it knows the 121 mice OpenRazer supports,
wired and wireless through their USB receiver. Settings are written to the mouse, so the app does not need to stay open.

- Tested on real hardware: Razer Viper Mini (including button remapping, which only it has so far).
- Other mice: settings come straight from OpenRazer's driver and should work, but haven't been tried on the real device yet.
- **Have another Razer mouse and a Mac?** Please try it and [open an issue](https://github.com/Reptile1234526/RazerMac/issues/new) saying which
  mouse you have and what worked. **Help > Copy Test Report** in the app collects the details.
- Not supported yet: keyboards, headsets, mouse mats and Bluetooth connections.

Build: `./build.sh` (needs only the Xcode Command Line Tools).
Check a mouse without changing anything: `"RazerMac.app/Contents/MacOS/RazerMac" --probe`.
Test every setting on the real mouse: `... --selftest` (quit the app first; it puts your settings back).

License: GPL-2.0-or-later (see LICENSE), because it includes OpenRazer's code.
Not affiliated with or endorsed by Razer. Razer is a trademark of Razer Inc.

## Testing without the mouse

`RazerMac --simtest <folder>` runs the self-test and loads the app for every supported mouse, each against a
simulated mouse that answers like a real one (a "set" is stored and the matching "get" returns it). It writes
`report.txt` plus one log per model of every USB message sent. `RAZERMAC_SIMULATE=00AA,0016 RazerMac` opens the
whole app with those simulated mice, for checking screens. The simulation can't tell whether a real mouse accepts
a command; that still needs the hardware (`RazerMac --probe` is read-only and safe to ask a friend to run).

## Website

`site/` is the download page, live at https://razermac.avi-agent-hub.workers.dev: a Cloudflare Worker whose pages are in `site/public/`.
`site/src/index.ts` counts downloads of the app in a Durable Object and sends the new total to every open page. Each
person counts once: it keeps a keyed hash of their internet address, not the address itself.

To ship a new version: bump the version in `build.sh`, commit, run `./release.sh`, update the version, file names and
SHA-256 in `site/public/index.html`, then `cd site && npm ci && npm test -- --run && npx cf deploy`.

`cf deploy site-offline` swaps in a "coming soon" page.

## Testers

Private test builds are invite-only, served by the Worker in `reports/` (page, downloads and feedback form, all under
`/t/<code>/`; reports are kept in a D1 database). See TESTER-KIT.md for the invite, revoke and read commands.
For a new beta build: run `./release.sh`, copy the DMG and source zip from `dist/` into `reports/public/files/`,
update the file names in `reports/public/testers.html` and `reports/src/index.ts`, then `cd reports && npm test && cf deploy`.
