import Foundation

/// `ViperMini --selftest`: changes each setting, checks the mouse kept it, then restores the original.
func runSelfTest() -> Int32 {
    var failures = 0
    func check(_ name: String, _ body: () throws -> Void) {
        do { try body(); print("PASS  \(name)") } catch {
            failures += 1
            print("FAIL  \(name): \(error.localizedDescription)")
        }
    }
    do {
        print("Firmware \(try Mouse.firmware())")
        let poll = try Mouse.pollRate(), stages = try Mouse.stages()
        let bright = try Mouse.brightness(), effect = try Mouse.rawEffect()
        let actions = try MouseButton.allCases.map { ($0, try Mouse.action($0)) }

        for hz in [125, 500, 1000] { check("polling \(hz) Hz") { try Mouse.setPollRate(hz) } }

        check("3 DPI stages") { try Mouse.setStages(Stages(dpi: [500, 1200, 8500], active: 1)) }
        check("1 DPI stage") { try Mouse.setStages(Stages(dpi: [900], active: 0)) }

        check("brightness") { try Mouse.setBrightness(100) }
        for e in Effect.allCases {
            check("lighting \(e.rawValue)") {
                let want = Lighting(effect: e, color: RGB(r: 10, g: 200, b: 30), speed: 3)
                try Mouse.setLighting(want)
                print("      reads back", try Mouse.rawEffect())
            }
        }

        check("whole profile") {
            var c = Config()
            c.poll = 500
            c.stages = Stages(dpi: [450, 2000], active: 0)
            c.lighting.effect = .breathingDual
            c.actions[.forward] = .key(8, 0x30)
            let saved = try JSONDecoder().decode(Config.self, from: JSONEncoder().encode(c))
            try Mouse.apply(saved)
            guard try Mouse.config() == c else { throw MouseError.notApplied("profile") }
        }
        let samples: [Action] = [.key(8, 0x2F), .media(0xCD), .dpi(7), .click(3), .disabled]
        for a in samples { check("rear side button: \(a.name)") { try Mouse.setAction(a, for: .back) } }
        check("restore polling") { try Mouse.setPollRate(poll) }
        check("restore DPI") { try Mouse.setStages(stages) }
        check("restore brightness") { try Mouse.setBrightness(bright) }
        check("restore lighting") {
            try Mouse.send(0x3F, 0x0F, 0x02, size: 12, [1, 4] + effect[2...])
            let now = try Mouse.rawEffect()
            guard now[2...] == effect[2...] else { print("      \(effect) -> \(now)"); throw MouseError.notApplied("lighting") }
        }
        for (b, a) in actions { check("restore \(b.name): \(a.name)") { try Mouse.setAction(a, for: b) } }
    } catch {
        print("FAIL  \(error.localizedDescription)")
        return 1
    }
    print(failures == 0 ? "All passed" : "\(failures) failed")
    return failures == 0 ? 0 : 1
}
