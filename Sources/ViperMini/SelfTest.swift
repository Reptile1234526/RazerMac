// SPDX-License-Identifier: GPL-2.0-or-later
import Foundation

/// `ViperMini --selftest`: changes each setting on the first supported mouse, checks the mouse kept it,
/// then puts everything back.
func runSelfTest() -> Int32 {
    var failures = 0
    func check(_ name: String, _ body: () throws -> Void) {
        do { try body(); print("PASS  \(name)") } catch {
            failures += 1
            print("FAIL  \(name): \(error.localizedDescription)")
        }
    }
    guard let f = Found.scan().first(where: { $0.info != nil }), let info = f.info,
          let d = Device(pid: f.pid, id: f.id, info: info) else {
        print("FAIL  no supported mouse connected")
        return 1
    }
    print("Testing \(info.name)")
    do {
        print("Firmware \((try? Mouse.firmware(d)) ?? "?")")
        let original = try Mouse.config(d, remembered: nil)
        let viperEffect = info.isViperMini ? Array(try d.command(0x3F, 0x0F, 0x82, size: 12, [1, 4])[0..<12]) : []

        for hz in info.pollRates { check("polling \(hz) Hz") { try Mouse.setPollRate(d, hz) } }

        if info.stages {
            check("3 DPI stages") { try Mouse.setStages(d, Stages(dpi: [500, 1200, info.dpiRange.upperBound], active: 1)) }
            check("1 DPI stage") { try Mouse.setStages(d, Stages(dpi: [900], active: 0)) }
        } else if info.dpi {
            check("DPI 1200") { try Mouse.setStages(d, Stages(dpi: [1200], active: 0)) }
        }

        for z in info.zoneList {
            if info.hasBrightness(z) { check("\(z.name) brightness") { try Mouse.setBrightness(d, z, 100) } }
            for e in info.effects(z) {
                check("\(z.name) lighting \(e.rawValue)") {
                    var want = Lighting(effect: e, color: RGB(r: 10, g: 200, b: 30))
                    want.speed = 3
                    try Mouse.setLighting(d, z, want)
                }
            }
        }

        if info.canRemap {
            check("whole profile") {
                var c = Config()
                c.poll = 500
                c.stages = Stages(dpi: [450, 2000], active: 0)
                c.lighting.effect = .breathingDual
                c.actions[.forward] = .key(8, 0x30)
                let saved = try JSONDecoder().decode(Config.self, from: JSONEncoder().encode(c))
                try Mouse.apply(d, saved)
                guard try Mouse.config(d, remembered: nil) == c else { throw MouseError.notApplied("profile") }
            }
            let samples: [Action] = [.key(8, 0x2F), .media(0xCD), .dpi(7), .click(3), .disabled]
            for a in samples { check("rear side button: \(a.name)") { try Mouse.setAction(d, a, for: .back) } }
            // Writes left click back as itself, so the test never leaves you without a click.
            check("left button (rewritten as left click)") { try Mouse.setAction(d, .click(1), for: .left) }
        }

        check("restore settings") { try Mouse.apply(d, original) }
        if info.isViperMini {
            check("restore lighting exactly") {
                try d.command(0x3F, 0x0F, 0x02, size: 12, [1, 4] + viperEffect[2...])
                let now = Array(try d.command(0x3F, 0x0F, 0x82, size: 12, [1, 4])[0..<12])
                guard now[2...] == viperEffect[2...] else { print("      \(viperEffect) -> \(now)"); throw MouseError.notApplied("lighting") }
            }
        }
    } catch {
        print("FAIL  \(error.localizedDescription)")
        return 1
    }
    print(failures == 0 ? "All passed" : "\(failures) failed")
    return failures == 0 ? 0 : 1
}
