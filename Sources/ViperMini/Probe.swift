import Foundation
import COpenRazer

/// `ViperMini --probe`: lists Razer devices and reads every setting OpenRazer's driver can read. Changes nothing.
func runProbe() -> Int32 {
    print(probeText(full: true), terminator: "")
    return 0
}

/// What the probe found, as text. Without `full`, the serial number and USB location are left out (for test reports).
func probeText(full: Bool) -> String {
    var out = ""
    func print(_ s: String) { out += s + "\n" }
    var pids = [UInt16](repeating: 0, count: 16), ids = [UInt64](repeating: 0, count: 16)
    let n = Int(orz_list(&pids, &ids, 16))
    print("\(n) Razer device(s)")
    let reads = ["firmware_version", "device_type", "device_serial", "poll_rate", "dpi", "dpi_stages", "device_mode",
                 "matrix_brightness", "logo_led_brightness", "scroll_led_brightness", "charge_level", "charge_status",
                 "device_idle_time", "charge_low_threshold", "scroll_mode", "scroll_acceleration", "scroll_smart_reel"]
    for i in 0..<n {
        let name = MouseInfo.find(pids[i])?.name ?? "not in RazerMac's list"
        print(String(format: "== 1532:%04X ", pids[i]) + name + (full ? " (id \(ids[i]))" : ""))
        guard let d = orz_open(pids[i], ids[i]) else { print("  can't open"); continue }
        defer { orz_close(d) }
        if let info = MouseInfo.find(pids[i]), info.canRemap, let dev = Device(pid: pids[i], id: ids[i], info: info) {
            for b: UInt8 in [0x01, 0x02, 0x03, 0x04, 0x05, 0x60] {
                let r = (try? dev.command(0xFF, 0x02, 0x8C, size: 10, [1, b, 0])).map { Array($0[0..<10]) }
                print(String(format: "  button %02X: ", b) + (r.map { $0.map { String(format: "%02X", $0) }.joined(separator: " ") } ?? "no answer"))
            }
        }
        for r in reads where full || r != "device_serial" {
            var buf = [CChar](repeating: 0, count: 4096)
            let len = orz_read(d, r, &buf, 4096)
            if len >= 0 {
                let bytes = buf.prefix(Int(len)).map { UInt8(bitPattern: $0) }
                let text = String(decoding: bytes, as: UTF8.self).trimmingCharacters(in: .whitespacesAndNewlines)
                let printable = bytes.allSatisfy { $0 >= 32 && $0 < 127 || $0 == 10 }
                print("  \(r): \(printable ? text : bytes.map { String(format: "%02X", $0) }.joined(separator: " "))")
            } else {
                print("  \(r): error \(len) \(String(cString: orz_last_log()).trimmingCharacters(in: .whitespacesAndNewlines))")
            }
        }
    }
    return out
}

/// The report testers paste into the feedback form: app and Mac versions plus the probe, without serial numbers.
func testReport() -> String {
    let os = ProcessInfo.processInfo.operatingSystemVersion
    var arch = "unknown"
    #if arch(arm64)
    arch = "Apple silicon"
    #elseif arch(x86_64)
    arch = "Intel"
    #endif
    return "RazerMac \(appVersion) test report\nmacOS \(os.majorVersion).\(os.minorVersion).\(os.patchVersion), \(arch)\n" + probeText(full: false)
}
