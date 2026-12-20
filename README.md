# Viper Mini for Mac

Settings app for the wired Razer Viper Mini (USB 1532:008A): DPI stages, polling rate, lighting and button remapping.

Version 2.0 adds a System Settings-style window, an on-screen DPI indicator when you press the DPI button, a menu bar icon for quick switching, a Profiles page (rename, duplicate, import, export), and a Settings window (⌘,) with Open at login.
Everything is written to the mouse, so the app does not need to stay open.
Profiles are saved copies of all settings, kept on the Mac and written to the mouse when you pick one.

- Build: `./build.sh` (needs only the Xcode Command Line Tools)
- Test on the real mouse: `"Viper Mini.app/Contents/MacOS/ViperMini" --selftest` (quit the app first; it restores your settings)

Not affiliated with Razer. Protocol details come from the OpenRazer project and from reading the mouse's own replies.
