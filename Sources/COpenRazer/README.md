# COpenRazer

OpenRazer's mouse driver code, running on macOS.

- `upstream/` holds files from [OpenRazer](https://github.com/openrazer/openrazer) (GPL-2.0-or-later), from commit d2ef6275b0a4 (2026-12-08).
  `razermouse_attrs.inc` is lines 1 to 6099 of `driver/razermouse_driver.c`: every setting, without the Linux input and module code.
- `shim/` stands in for the few Linux kernel functions that code uses.
- `glue.c` sends the USB requests through IOKit, finds Razer devices, and gives Swift a small read/write API (`include/openrazer_mac.h`).
- `attr_table.inc` lists every setting; it is generated from the driver's `DEVICE_ATTR` list.

To update: copy the new upstream files in, cut `razermouse_driver.c` before its first `DEVICE_ATTR`, regenerate
`attr_table.inc`, and run `Tools/make_devices.py` on OpenRazer's `daemon/openrazer_daemon/hardware/mouse.py`.
