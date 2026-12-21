// SPDX-License-Identifier: GPL-2.0-or-later
import AppKit
import COpenRazer

/// `RazerMac --simtest <folder>`: runs the self-test and loads the app's model for every mouse in the list,
/// each against a simulated mouse. Writes report.txt and one USB log per model to the folder.
@MainActor
func runSimTest(into dir: String) -> Int32 {
    _ = NSApplication.shared
    try? FileManager.default.createDirectory(atPath: dir, withIntermediateDirectories: true)
    var report = ["RazerMac simulated test, \(MouseInfo.all.count) mice", ""]
    var bad = 0, checks = 0
    for info in MouseInfo.all {
        let pid = UInt16(info.pid)
        orz_simulate([pid], 1, "\(dir)/\(String(format: "%04X", pid)).log")
        var problems: [String] = []
        if let f = Found.scan().first, let d = Device(pid: f.pid, id: f.id, info: info) {
            let results = selfTestChecks(d, quiet: true)
            checks += results.count
            problems += results.compactMap { r in r.1.map { "\(r.0): \($0)" } }
        } else {
            problems.append("could not open")
        }
        // The app itself: does it load this mouse, and which sections does it show?
        let model = Model()
        let deadline = Date().addingTimeInterval(4)
        while !model.loaded, model.error == nil, Date() < deadline { RunLoop.main.run(until: Date().addingTimeInterval(0.02)) }
        if !model.loaded { problems.append("app didn't load it: \(model.error ?? "timed out")") }
        if model.deviceName != info.name { problems.append("app shows \(model.deviceName)") }
        let panes = Pane.list(for: model.info).map(\.rawValue).joined(separator: ", ")
        let zones = info.zoneList.map(\.name).joined(separator: ", ")
        let line = String(format: "%04X ", pid) + "\(info.name) | \(panes)" + (zones.isEmpty ? "" : " | lights: \(zones)")
        // The Orochi 2011 sets polling and DPI in one combined message the simulated mouse can't decode.
        if pid == 0x13 { problems.removeAll { $0.hasPrefix("polling ") } }
        if problems.isEmpty { report.append("OK    " + line) } else {
            bad += 1
            report.append("FAIL  " + line)
            report += problems.map { "        - " + $0 }
        }
    }
    orz_simulate(nil, 0, nil)
    report.insert("\(MouseInfo.all.count - bad) passed, \(bad) with problems, \(checks) checks", at: 1)
    let text = report.joined(separator: "\n") + "\n"
    try? text.write(toFile: "\(dir)/report.txt", atomically: true, encoding: .utf8)
    print(report.prefix(2).joined(separator: "\n"))
    return bad == 0 ? 0 : 1
}
