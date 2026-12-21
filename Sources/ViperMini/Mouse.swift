// SPDX-License-Identifier: GPL-2.0-or-later
import COpenRazer
import Foundation

struct RGB: Codable, Hashable {
    var r: UInt8, g: UInt8, b: UInt8
    var bytes: [UInt8] { [r, g, b] }
}

struct Stages: Codable, Equatable {
    var dpi: [Int]
    var active: Int // index into dpi
}

enum Effect: String, Codable, CaseIterable, Identifiable {
    case off = "Off", on = "On", solid = "Static", breathing = "Breathing", breathingDual = "Breathing, two colors"
    case breathingRandom = "Breathing, random colors", spectrum = "Spectrum", wave = "Wave", reactive = "Reactive"
    var id: String { rawValue }
    var usesColor: Bool { [.solid, .breathing, .breathingDual, .reactive].contains(self) }
    /// The name OpenRazer's device list uses for this effect.
    var openRazerName: String {
        switch self {
        case .off: return "none"
        case .on: return "on"
        case .solid: return "static"
        case .breathing: return "breath_single"
        case .breathingDual: return "breath_dual"
        case .breathingRandom: return "breath_random"
        case .spectrum: return "spectrum"
        case .wave: return "wave"
        case .reactive: return "reactive"
        }
    }
}

struct Lighting: Codable, Equatable {
    var effect = Effect.spectrum
    var color = RGB(r: 0, g: 255, b: 0)
    var color2 = RGB(r: 0, g: 80, b: 255) // two-color breathing only
    var speed = 2 // reactive only, 1 (short) to 4 (long)
    var direction = 1 // wave only, 1 or 2

    init() {}
    init(effect: Effect, color: RGB = RGB(r: 0, g: 255, b: 0)) { self.effect = effect; self.color = color }
    init(from d: Decoder) throws {
        let c = try d.container(keyedBy: CodingKeys.self)
        effect = (try? c.decode(Effect.self, forKey: .effect)) ?? .spectrum
        color = try c.decodeIfPresent(RGB.self, forKey: .color) ?? color
        color2 = try c.decodeIfPresent(RGB.self, forKey: .color2) ?? color2
        speed = try c.decodeIfPresent(Int.self, forKey: .speed) ?? speed
        direction = try c.decodeIfPresent(Int.self, forKey: .direction) ?? direction
    }

    /// The Viper Mini's own lighting command, after the storage and LED bytes (checked on the real mouse).
    var viperPayload: [UInt8] {
        let c = color.bytes
        switch effect {
        case .off: return [0, 0, 0, 0]
        case .on, .solid: return [1, 0, 0, 1] + c
        case .breathing: return [2, 1, 0, 1] + c
        case .breathingDual: return [2, 2, 0, 2] + c + color2.bytes
        case .breathingRandom: return [2, 0, 0, 0]
        case .spectrum, .wave: return [3, 0, 0, 0]
        case .reactive: return [5, 0, UInt8(speed), 1] + c
        }
    }

    /// The OpenRazer setting suffix and the bytes it takes.
    var openRazerWrite: (String, [UInt8]) {
        switch effect {
        case .off: return ("matrix_effect_none", [1])
        case .on: return ("matrix_effect_on", [1])
        case .solid: return ("matrix_effect_static", color.bytes)
        case .breathing: return ("matrix_effect_breath", color.bytes)
        case .breathingDual: return ("matrix_effect_breath", color.bytes + color2.bytes)
        case .breathingRandom: return ("matrix_effect_breath", [1])
        case .spectrum: return ("matrix_effect_spectrum", [1])
        case .wave: return ("matrix_effect_wave", Array(String(direction).utf8))
        case .reactive: return ("matrix_effect_reactive", [UInt8(speed)] + color.bytes)
        }
    }

    // Two settings are the same if the mouse would behave the same, whatever the unused values are.
    static func == (a: Lighting, b: Lighting) -> Bool {
        a.effect == b.effect && a.openRazerWrite.1 == b.openRazerWrite.1
    }
}

/// A lit area of a mouse.
enum Zone: String, Codable, CaseIterable, Identifiable, CodingKeyRepresentable {
    case all, logo, scroll, backlight, left, right
    var id: String { rawValue }
    var name: String {
        switch self {
        case .all: return "Whole mouse"
        case .logo: return "Logo"
        case .scroll: return "Scroll wheel"
        case .backlight: return "Underglow"
        case .left: return "Left side"
        case .right: return "Right side"
        }
    }
    /// Where the zone's settings start in the driver ("logo_matrix_effect_static" and so on).
    var prefix: String { self == .all ? "" : rawValue + "_" }
    var brightnessSetting: String { self == .all ? "matrix_brightness" : rawValue + "_led_brightness" }
}

/// Everything the app can change, as one value. Profiles are saved copies of this.
struct Config: Codable, Equatable {
    var poll = 1000
    var stages = Stages(dpi: [400, 800, 1600, 3200, 6400], active: 1)
    var brightness = 255           // the main zone
    var lighting = Lighting()      // the main zone
    var zones: [Zone: Lighting] = [:]         // any other zones
    var zoneBrightness: [Zone: Int] = [:]
    var actions = Dictionary(uniqueKeysWithValues: MouseButton.allCases.map { ($0, $0.factory) })

    init() {}
    init(from d: Decoder) throws {
        let c = try d.container(keyedBy: CodingKeys.self)
        poll = try c.decodeIfPresent(Int.self, forKey: .poll) ?? poll
        stages = try c.decodeIfPresent(Stages.self, forKey: .stages) ?? stages
        brightness = try c.decodeIfPresent(Int.self, forKey: .brightness) ?? brightness
        lighting = try c.decodeIfPresent(Lighting.self, forKey: .lighting) ?? lighting
        zones = (try? c.decodeIfPresent([Zone: Lighting].self, forKey: .zones)) ?? [:]
        zoneBrightness = (try? c.decodeIfPresent([Zone: Int].self, forKey: .zoneBrightness)) ?? [:]
        // Profiles saved before a button could be changed keep that button's factory action.
        let saved = try c.decodeIfPresent([MouseButton: Action].self, forKey: .actions) ?? [:]
        actions.merge(saved) { _, new in new }
    }

    func light(_ z: Zone, main: Zone?) -> Lighting { z == main ? lighting : zones[z] ?? Lighting() }
    func bright(_ z: Zone, main: Zone?) -> Int { z == main ? brightness : zoneBrightness[z] ?? 255 }
}

/// Settings that belong to the mouse rather than to a profile.
struct Extras: Equatable {
    var battery: Int?       // percent
    var charging: Bool?
    var idleMinutes: Int?
    var lowBattery: Int?    // percent
    var freeSpin: Bool?
    var scrollAcceleration: Bool?
    var smartReel: Bool?
}

/// What OpenRazer knows about one model.
struct MouseInfo: Decodable, Identifiable {
    struct ZoneInfo: Decodable { var effects: [String]; var brightness: Bool }
    var name: String
    var pid: Int
    var dpiMax: Int?
    var dpiList: [Int]?
    var pollRates: [Int]
    var dpi: Bool
    var dpiByte: Bool
    var stages: Bool
    var battery: Bool
    var charging: Bool
    var idleTime: Bool
    var lowBattery: Bool
    var scrollMode: Bool
    var scrollAccel: Bool
    var smartReel: Bool
    var zones: [String: ZoneInfo]
    var id: Int { pid }

    /// Zones in a sensible order, the main one first.
    var zoneList: [Zone] { [.logo, .all, .backlight, .scroll, .left, .right].filter { zones[$0.rawValue] != nil } }
    var mainZone: Zone? { zoneList.first }
    func effects(_ z: Zone) -> [Effect] {
        let names = Set(zones[z.rawValue]?.effects ?? [])
        return Effect.allCases.filter { names.contains($0.openRazerName) }
    }
    func hasBrightness(_ z: Zone) -> Bool { zones[z.rawValue]?.brightness ?? false }
    var dpiRange: ClosedRange<Int> { 100...max(dpiMax ?? 8500, 200) }
    var isViperMini: Bool { pid == 0x008A }
    var canRemap: Bool { isViperMini } // only checked on the real mouse so far
    var hasPower: Bool { battery || idleTime || lowBattery }
    var hasScroll: Bool { scrollMode || scrollAccel || smartReel }
    var shortName: String { name.hasPrefix("Razer ") ? String(name.dropFirst(6)) : name }

    static let all: [MouseInfo] = {
        struct File: Decodable { var mice: [MouseInfo] }
        var mice = (try? JSONDecoder().decode(File.self, from: Data(catalogJSON.utf8)).mice) ?? []
        // These use the older polling command, which only knows 125, 500 and 1000 Hz (anything else becomes 500).
        let oldPolling: Set<Int> = [0xC7, 0xC8, 0xD0, 0xD1]
        for i in mice.indices where oldPolling.contains(mice[i].pid) {
            mice[i].pollRates = mice[i].pollRates.filter { [125, 500, 1000].contains($0) }
        }
        return mice
    }()
    /// The DeathAdder 3.5G takes one DPI value for both directions.
    var singleDPI: Bool { [0x16, 0x29].contains(pid) }
    /// Mice that only have a few fixed DPI settings (others become the highest).
    var dpiSteps: [Int]? { singleDPI ? [450, 900, 1800, 3500] : nil }
    static func find(_ pid: UInt16) -> MouseInfo? { all.first { $0.pid == Int(pid) } }
}

enum MouseError: LocalizedError {
    case gone, failed(String), notApplied(String), unsupported(String)
    var errorDescription: String? {
        switch self {
        case .gone: return "The mouse is not connected."
        case .failed(let why): return why.isEmpty ? "The mouse did not answer. Try unplugging it and plugging it back in." : "The mouse refused: \(why)"
        case .notApplied(let what): return "The mouse did not keep the new \(what)."
        case .unsupported(let what): return "This mouse doesn't support \(what)."
        }
    }
}

/// One open Razer mouse. Every call blocks, so use it from one background queue only.
final class Device: @unchecked Sendable {
    let pid: UInt16
    let id: UInt64
    let info: MouseInfo
    private let handle: OpaquePointer

    init?(pid: UInt16, id: UInt64, info: MouseInfo) {
        guard let h = orz_open(pid, id) else { return nil }
        self.pid = pid; self.id = id; self.info = info; handle = h
    }
    deinit { orz_close(handle) }

    private func fail(_ rc: Int32) -> MouseError {
        if rc == -ENODEV { return .gone }
        return .failed(String(cString: orz_last_log()).trimmingCharacters(in: .whitespacesAndNewlines))
    }

    func read(_ setting: String) throws -> [UInt8] {
        var buf = [CChar](repeating: 0, count: 4096)
        let n = orz_read(handle, setting, &buf, 4096)
        guard n >= 0 else { throw fail(n) }
        return buf.prefix(Int(n)).map { UInt8(bitPattern: $0) }
    }
    func text(_ setting: String) throws -> String {
        String(decoding: try read(setting), as: UTF8.self).trimmingCharacters(in: .whitespacesAndNewlines)
    }
    func number(_ setting: String) throws -> Int {
        guard let v = Int(try text(setting)) else { throw MouseError.failed("unexpected answer for \(setting)") }
        return v
    }
    func write(_ setting: String, _ bytes: [UInt8]) throws {
        let n = orz_write(handle, setting, bytes, Int32(bytes.count))
        guard n >= 0 else { throw fail(n) }
    }
    func write(_ setting: String, number: Int) throws { try write(setting, Array(String(number).utf8)) }

    /// One raw command, for things the driver doesn't cover. Returns the 80 argument bytes of the answer.
    @discardableResult
    func command(_ tx: UInt8, _ cls: UInt8, _ cmd: UInt8, size: Int, _ args: [UInt8] = []) throws -> [UInt8] {
        let out = args + [UInt8](repeating: 0, count: max(0, size - args.count))
        var reply = [UInt8](repeating: 0, count: 80)
        let rc = orz_command(handle, tx, cls, cmd, UInt8(size), out, &reply)
        guard rc == 0 else { throw fail(rc) }
        return reply
    }
}

/// A Razer device that is plugged in.
struct Found: Identifiable, Hashable {
    var pid: UInt16
    var id: UInt64
    var info: MouseInfo? { MouseInfo.find(pid) }
    var name: String { info?.name ?? String(format: "Razer device 1532:%04X", pid) }

    static func scan() -> [Found] {
        var pids = [UInt16](repeating: 0, count: 32), ids = [UInt64](repeating: 0, count: 32)
        let n = Int(orz_list(&pids, &ids, 32))
        return (0..<n).map { Found(pid: pids[$0], id: ids[$0]) }
    }
    static func == (a: Found, b: Found) -> Bool { a.pid == b.pid && a.id == b.id }
    func hash(into h: inout Hasher) { h.combine(pid); h.combine(id) }
}

/// Reads and writes settings, choosing the right commands for the model.
enum Mouse {
    private static let logo: UInt8 = 0x04
    private static let store: UInt8 = 0x01

    static func firmware(_ d: Device) throws -> String {
        let t = try d.text("firmware_version")
        return t.hasPrefix("v") ? String(t.dropFirst()) : t
    }

    // MARK: Polling rate

    static func pollRate(_ d: Device) throws -> Int { try d.number("poll_rate") }

    static func setPollRate(_ d: Device, _ hz: Int) throws {
        try d.write("poll_rate", number: hz)
        guard try pollRate(d) == hz else { throw MouseError.notApplied("polling rate") }
    }

    // MARK: DPI

    static func liveDPI(_ d: Device) throws -> Int {
        let t = try d.text("dpi")
        guard let v = Int(t.split(separator: ":").first ?? "") else { throw MouseError.failed("unexpected DPI answer") }
        return v
    }

    private static func dpiBytes(_ v: Int) -> [UInt8] { [UInt8(v >> 8), UInt8(v & 0xFF)] }

    static func stages(_ d: Device) throws -> Stages {
        guard d.info.stages else { return Stages(dpi: [try liveDPI(d)], active: 0) }
        let r = try d.read("dpi_stages")
        guard r.count >= 5 else { throw MouseError.failed("unexpected DPI stage answer") }
        var dpi: [Int] = []
        var o = 1
        while o + 3 < r.count { dpi.append(Int(r[o]) << 8 | Int(r[o + 1])); o += 4 }
        return Stages(dpi: dpi, active: min(max(Int(r[0]) - 1, 0), dpi.count - 1))
    }

    static func setStages(_ d: Device, _ s: Stages) throws {
        let live = s.dpi[s.active]
        if d.info.stages {
            var bytes: [UInt8] = [UInt8(s.active + 1)]
            for v in s.dpi { bytes += dpiBytes(v) + dpiBytes(v) }
            try d.write("dpi_stages", bytes)
        }
        try d.write("dpi", d.info.singleDPI ? dpiBytes(live) : dpiBytes(live) + dpiBytes(live))
        guard try stages(d) == s, try liveDPI(d) == live else { throw MouseError.notApplied("DPI") }
    }

    // MARK: Lighting

    static func brightness(_ d: Device, _ z: Zone) throws -> Int { try d.number(z.brightnessSetting) }

    static func setBrightness(_ d: Device, _ z: Zone, _ v: Int) throws {
        try d.write(z.brightnessSetting, number: v)
        guard try brightness(d, z) == v else { throw MouseError.notApplied("brightness") }
    }

    /// Only the Viper Mini can say what lighting it has; other mice keep what the app last set.
    static func lighting(_ d: Device) throws -> Lighting? {
        guard d.info.isViperMini else { return nil }
        let r = Array(try d.command(0x3F, 0x0F, 0x82, size: 12, [store, logo])[0..<12])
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

    static func setLighting(_ d: Device, _ z: Zone, _ l: Lighting) throws {
        if d.info.isViperMini && z == .logo {
            try d.command(0x3F, 0x0F, 0x02, size: 2 + l.viperPayload.count, [store, logo] + l.viperPayload)
            guard try lighting(d) == l else { throw MouseError.notApplied("lighting") }
            return
        }
        let (suffix, bytes) = l.openRazerWrite
        try d.write(z.prefix + suffix, bytes)
    }

    // MARK: Power and scroll wheel

    static func extras(_ d: Device) -> Extras {
        let i = d.info
        var e = Extras()
        if i.battery, let v = try? d.number("charge_level") { e.battery = Int((Double(v) / 255 * 100).rounded()) }
        if i.charging, let v = try? d.number("charge_status") { e.charging = v == 1 }
        if i.idleTime, let v = try? d.number("device_idle_time") { e.idleMinutes = max(1, v / 60) }
        if i.lowBattery, let v = try? d.number("charge_low_threshold") { e.lowBattery = Int((Double(v) / 255 * 100).rounded()) }
        if i.scrollMode, let v = try? d.number("scroll_mode") { e.freeSpin = v == 1 }
        if i.scrollAccel, let v = try? d.number("scroll_acceleration") { e.scrollAcceleration = v == 1 }
        if i.smartReel, let v = try? d.number("scroll_smart_reel") { e.smartReel = v == 1 }
        return e
    }

    static func setIdle(_ d: Device, minutes: Int) throws { try d.write("device_idle_time", number: minutes * 60) }
    static func setLowBattery(_ d: Device, percent: Int) throws {
        try d.write("charge_low_threshold", number: Int((Double(percent) * 2.55).rounded()))
    }
    static func setFreeSpin(_ d: Device, _ on: Bool) throws { try d.write("scroll_mode", number: on ? 1 : 0) }
    static func setScrollAcceleration(_ d: Device, _ on: Bool) throws { try d.write("scroll_acceleration", number: on ? 1 : 0) }
    static func setSmartReel(_ d: Device, _ on: Bool) throws { try d.write("scroll_smart_reel", number: on ? 1 : 0) }

    // MARK: Everything at once

    /// Reads what the mouse can report. Lighting it can't report comes from `remembered`.
    static func config(_ d: Device, remembered: Config?) throws -> Config {
        let i = d.info
        var c = remembered ?? Config()
        if !i.pollRates.isEmpty { c.poll = try pollRate(d) }
        if i.dpi { c.stages = try stages(d) }
        for z in i.zoneList where i.hasBrightness(z) {
            let v = try brightness(d, z)
            if z == i.mainZone { c.brightness = v } else { c.zoneBrightness[z] = v }
        }
        if let l = try lighting(d) { c.lighting = l }
        if i.canRemap {
            c.actions = Dictionary(uniqueKeysWithValues: try MouseButton.allCases.map { ($0, try action(d, $0)) })
        }
        return c
    }

    static func apply(_ d: Device, _ c: Config) throws {
        let i = d.info
        if !i.pollRates.isEmpty, i.pollRates.contains(c.poll) { try setPollRate(d, c.poll) }
        if i.dpi {
            var s = c.stages
            s.dpi = s.dpi.map { min(max($0, i.dpiRange.lowerBound), i.dpiRange.upperBound) }
            if !i.stages { s = Stages(dpi: [s.dpi[s.active]], active: 0) }
            try setStages(d, s)
        }
        for z in i.zoneList {
            if i.hasBrightness(z) { try setBrightness(d, z, c.bright(z, main: i.mainZone)) }
            let l = c.light(z, main: i.mainZone)
            if i.effects(z).contains(l.effect) { try setLighting(d, z, l) }
        }
        if i.canRemap { for (b, a) in c.actions { try setAction(d, a, for: b) } }
    }

    // MARK: Buttons (Viper Mini)

    /// The 7 bytes describing what a button does: function class, data length, 5 data bytes.
    static func action(_ d: Device, _ b: MouseButton, profile: UInt8 = 1) throws -> Action {
        let r = try d.command(0xFF, 0x02, 0x8C, size: 10, [profile, b.rawValue, 0])
        return Action(bytes: Array(r[3..<10]))
    }

    static func setAction(_ d: Device, _ a: Action, for b: MouseButton) throws {
        guard d.info.canRemap else { throw MouseError.unsupported("button remapping") }
        // Profile 1 is what the mouse remembers; profile 0 is what is in effect right now.
        for p: UInt8 in [1, 0] {
            try d.command(0xFF, 0x02, 0x0C, size: 10, [p, b.rawValue, 0] + a.bytes)
            guard try action(d, b, profile: p) == a else { throw MouseError.notApplied("button action") }
        }
    }
}
