import CRazer
import Foundation

struct RGB: Codable, Hashable {
    var r: UInt8, g: UInt8, b: UInt8
}

struct Stages: Codable, Equatable {
    var dpi: [Int]
    var active: Int // index into dpi
}

enum Effect: String, Codable, CaseIterable, Identifiable {
    case off = "Off", solid = "Static", breathing = "Breathing", breathingDual = "Breathing, two colors"
    case breathingRandom = "Breathing, random colors", spectrum = "Spectrum", reactive = "Reactive"
    var id: String { rawValue }
    var usesColor: Bool { [.solid, .breathing, .breathingDual, .reactive].contains(self) }
}

struct Lighting: Codable, Equatable {
    var effect = Effect.spectrum
    var color = RGB(r: 0, g: 255, b: 0)
    var color2 = RGB(r: 0, g: 80, b: 255) // two-color breathing only
    var speed = 2 // reactive only, 1 (short) to 4 (long)

    /// What is sent to the mouse after the storage and LED bytes.
    var payload: [UInt8] {
        let c = [color.r, color.g, color.b]
        switch effect {
        case .off: return [0, 0, 0, 0]
        case .solid: return [1, 0, 0, 1] + c
        case .breathing: return [2, 1, 0, 1] + c
        case .breathingDual: return [2, 2, 0, 2] + c + [color2.r, color2.g, color2.b]
        case .breathingRandom: return [2, 0, 0, 0]
        case .spectrum: return [3, 0, 0, 0]
        case .reactive: return [5, 0, UInt8(speed), 1] + c
        }
    }

    // Two settings are the same if the mouse would behave the same, whatever the unused colors are.
    static func == (a: Lighting, b: Lighting) -> Bool { a.payload == b.payload }
}

/// Everything the app can change, as one value. Profiles are saved copies of this.
struct Config: Codable, Equatable {
    var poll = 1000
    var stages = Stages(dpi: [400, 800, 1600, 3200, 6400], active: 1)
    var brightness = 255
    var lighting = Lighting()
    var actions = Dictionary(uniqueKeysWithValues: MouseButton.allCases.map { ($0, $0.factory) })
}

enum MouseError: LocalizedError {
    case code(Int)
    case notApplied(String)
    var errorDescription: String? {
        switch self {
        case .code(VM_NOT_FOUND): return "The mouse is not connected."
        case .code(VM_REJECTED): return "The mouse refused that setting."
        case .code: return "The mouse did not answer. Try unplugging it and plugging it back in."
        case .notApplied(let what): return "The mouse did not keep the new \(what)."
        }
    }
}

/// Talks to the mouse. Every call blocks, so use it from one background queue only.
enum Mouse {
    static let dpiRange = 100...8500
    private static let logo: UInt8 = 0x04
    private static let store: UInt8 = 0x01

    @discardableResult
    static func send(_ tx: UInt8, _ cls: UInt8, _ cmd: UInt8, size: Int, _ args: [UInt8] = []) throws -> [UInt8] {
        var out = args + [UInt8](repeating: 0, count: max(0, size - args.count))
        var reply = [UInt8](repeating: 0, count: 80)
        let rc = vm_send(tx, cls, cmd, UInt8(size), &out, &reply)
        guard Int(rc) == VM_OK else { throw MouseError.code(Int(rc)) }
        return reply
    }

    static var isConnected: Bool { vm_present() == 1 }

    static func firmware() throws -> String {
        let r = try send(0xFF, 0x00, 0x81, size: 2)
        return "\(r[0]).\(r[1])"
    }

    // MARK: Polling rate

    static func pollRate() throws -> Int {
        let v = Int(try send(0xFF, 0x00, 0x85, size: 1)[0])
        return v == 0 ? 0 : 1000 / v
    }

    static func setPollRate(_ hz: Int) throws {
        try send(0xFF, 0x00, 0x05, size: 1, [UInt8(1000 / hz)])
        guard try pollRate() == hz else { throw MouseError.notApplied("polling rate") }
    }

    // MARK: DPI

    static func liveDPI() throws -> Int {
        let r = try send(0xFF, 0x04, 0x85, size: 7, [0])
        return Int(r[1]) << 8 | Int(r[2])
    }

    static func stages() throws -> Stages {
        let r = try send(0xFF, 0x04, 0x86, size: 0x26, [store])
        let count = min(max(Int(r[2]), 1), 5)
        var dpi: [Int] = [], active = 0
        for i in 0..<count {
            let o = 3 + i * 7
            dpi.append(Int(r[o + 1]) << 8 | Int(r[o + 2]))
            if r[o] == r[1] { active = i }
        }
        return Stages(dpi: dpi, active: active)
    }

    static func setStages(_ s: Stages) throws {
        var a: [UInt8] = [store, UInt8(s.active + 1), UInt8(s.dpi.count)]
        for (i, d) in s.dpi.enumerated() {
            let hi = UInt8(d >> 8), lo = UInt8(d & 0xFF)
            a += [UInt8(i + 1), hi, lo, hi, lo, hi, lo]
        }
        try send(0xFF, 0x04, 0x06, size: 0x26, a)
        let d = s.dpi[s.active], hi = UInt8(d >> 8), lo = UInt8(d & 0xFF)
        try send(0xFF, 0x04, 0x05, size: 7, [store, hi, lo, hi, lo])
        guard try stages() == s, try liveDPI() == d else { throw MouseError.notApplied("DPI") }
    }

    // MARK: Lighting

    static func brightness() throws -> Int {
        Int(try send(0x3F, 0x0F, 0x84, size: 3, [store, logo])[2])
    }

    static func setBrightness(_ v: Int) throws {
        try send(0x3F, 0x0F, 0x04, size: 3, [store, logo, UInt8(v)])
        guard try brightness() == v else { throw MouseError.notApplied("brightness") }
    }

    static func rawEffect() throws -> [UInt8] {
        Array(try send(0x3F, 0x0F, 0x82, size: 12, [store, logo])[0..<12])
    }

    static func lighting() throws -> Lighting {
        let r = try rawEffect()
        var l = Lighting()
        switch r[2] {
        case 0: l.effect = .off
        case 1: l.effect = .solid
        case 2: l.effect = r[3] == 1 ? .breathing : r[3] == 2 ? .breathingDual : .breathingRandom
        case 5: l.effect = .reactive
        default: l.effect = .spectrum
        }
        if l.effect.usesColor { l.color = RGB(r: r[6], g: r[7], b: r[8]) }
        if l.effect == .breathingDual { l.color2 = RGB(r: r[9], g: r[10], b: r[11]) }
        if l.effect == .reactive { l.speed = min(max(Int(r[4]), 1), 4) }
        return l
    }

    static func setLighting(_ l: Lighting) throws {
        try send(0x3F, 0x0F, 0x02, size: 2 + l.payload.count, [store, logo] + l.payload)
        guard try lighting() == l else { throw MouseError.notApplied("lighting") }
    }

    // MARK: Everything at once

    static func config() throws -> Config {
        Config(poll: try pollRate(), stages: try stages(), brightness: try brightness(), lighting: try lighting(),
               actions: Dictionary(uniqueKeysWithValues: try MouseButton.allCases.map { ($0, try action($0)) }))
    }

    static func apply(_ c: Config) throws {
        try setPollRate(c.poll)
        try setStages(c.stages)
        try setBrightness(c.brightness)
        try setLighting(c.lighting)
        for (b, a) in c.actions { try setAction(a, for: b) }
    }

    // MARK: Buttons

    /// The 7 bytes describing what a button does: function class, data length, 5 data bytes.
    static func action(_ b: MouseButton, profile: UInt8 = 1) throws -> Action {
        let r = try send(0xFF, 0x02, 0x8C, size: 10, [profile, b.rawValue, 0])
        return Action(bytes: Array(r[3..<10]))
    }

    static func setAction(_ a: Action, for b: MouseButton) throws {
        // Profile 1 is what the mouse remembers; profile 0 is what is in effect right now.
        for p: UInt8 in [1, 0] {
            try send(0xFF, 0x02, 0x0C, size: 10, [p, b.rawValue, 0] + a.bytes)
            guard try action(b, profile: p) == a else { throw MouseError.notApplied("button action") }
        }
    }
}
