import Foundation
import COpenRazer

/// `ViperMini --probe`: lists Razer devices and reads every setting OpenRazer's driver can read. Changes nothing.
func runProbe() -> Int32 {
    var pids = [UInt16](repeating: 0, count: 16), ids = [UInt64](repeating: 0, count: 16)
    let n = Int(orz_list(&pids, &ids, 16))
    print("\(n) Razer device(s)")
    let reads = ["firmware_version", "device_type", "device_serial", "poll_rate", "dpi", "dpi_stages", "device_mode",
                 "matrix_brightness", "logo_led_brightness", "scroll_led_brightness", "charge_level", "charge_status",
                 "device_idle_time", "charge_low_threshold", "scroll_mode", "scroll_acceleration", "scroll_smart_reel"]
    for i in 0..<n {
        print(String(format: "== 1532:%04X id %llu", pids[i], ids[i]))
        guard let d = orz_open(pids[i], ids[i]) else { print("  can't open"); continue }
        defer { orz_close(d) }
        for r in reads {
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
    return 0
}
