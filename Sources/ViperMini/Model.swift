import SwiftUI

struct Profile: Codable, Identifiable {
    var id = UUID()
    var name: String
    var config: Config
    var pid: Int? // the model it was saved for; profiles from version 1 and 2 are Viper Mini ones

    var model: Int { pid ?? 0x008A }
}

@MainActor
final class Model: ObservableObject {
    @Published var connected = false
    @Published var loaded = false
    @Published var error: String?
    @Published var firmware = ""
    @Published var config = Config()
    @Published var extras = Extras()
    /// The mouse button being pressed right now, so the drawing can light it up.
    @Published private(set) var pressed: MouseButton?
    /// For --snapshot: draws the window as if this button were held down.
    func showPressed(_ b: MouseButton?) { pressed = b }
    private var pressMonitors: [Any] = []
    private var flashTask: Task<Void, Never>?
    private let hid = HIDWatcher()
    /// Whether presses come straight from the mouse (so remapped buttons light up too).
    @Published private(set) var readingMouse = false
    @Published private(set) var allProfiles: [Profile] = []
    /// Every Razer device plugged in, and the one this window shows.
    @Published private(set) var found: [Found] = []
    @Published private(set) var selected: Found?
    private var device: Device?

    var info: MouseInfo? { selected?.info }
    var deviceName: String { selected?.name ?? "No mouse" }
    /// Profiles saved for the mouse being shown.
    var profiles: [Profile] { allProfiles.filter { $0.model == Int(selected?.pid ?? 0x008A) } }
    var supported: Bool { info != nil }

    /// The DPI the mouse is using right now.
    var liveDPI: Int { config.stages.dpi.indices.contains(config.stages.active) ? config.stages.dpi[config.stages.active] : 0 }

    private let queue = DispatchQueue(label: "mouse")
    private var pending: [String: Task<Void, Never>] = [:]
    private var edits = 0      // bumped on every change, so a stale read never overwrites it
    private var inFlight = 0
    private var timer: Timer?

    init() {
        if let d = UserDefaults.standard.data(forKey: "profiles"),
           let p = try? JSONDecoder().decode([Profile].self, from: d) { allProfiles = p }
        watchPresses()
        tick()
        timer = Timer.scheduledTimer(withTimeInterval: 1, repeats: true) { [weak self] _ in
            Task { @MainActor in self?.tick() }
        }
    }

    private func onQueue<T>(_ work: @escaping () throws -> T) async -> Result<T, Error> {
        await withCheckedContinuation { c in queue.async { c.resume(returning: Result(catching: work)) } }
    }

    /// Follows clicks so the drawing can glow the button you press. Trackpad clicks are left out.
    private func watchPresses() {
        let kinds: NSEvent.EventTypeMask = [.leftMouseDown, .leftMouseUp, .rightMouseDown, .rightMouseUp, .otherMouseDown, .otherMouseUp]
        let handle: (NSEvent) -> Void = { [weak self] e in
            guard e.subtype != .touch else { return }
            let down = [.leftMouseDown, .rightMouseDown, .otherMouseDown].contains(e.type)
            let n = e.buttonNumber + 1
            Task { @MainActor in self?.press(n, down: down) }
        }
        if let m = NSEvent.addLocalMonitorForEvents(matching: kinds, handler: { handle($0); return $0 }) { pressMonitors.append(m) }
        if let m = NSEvent.addGlobalMonitorForEvents(matching: kinds, handler: handle) { pressMonitors.append(m) }
    }

    private func press(_ n: Int, down: Bool) {
        guard connected, supported, !readingMouse else { return }
        // A remapped button sends what it was set to, so look for the button that sends this click.
        let mapped = (info?.canRemap == true) ? MouseButton.allCases.first { config.actions[$0] == .click(UInt8(clamping: n)) } : nil
        let fallback: [Int: MouseButton] = [1: .left, 2: .right, 3: .middle, 4: .back, 5: .forward]
        guard let b = mapped ?? fallback[n] else { return }
        if down {
            flashTask?.cancel()
            pressed = b
        } else if pressed == b {
            flash(b, after: 0.12)
        }
    }

    /// Reads the mouse directly when that's turned on and allowed; checked every second.
    private func updateHID() {
        let want = UserDefaults.standard.bool(forKey: HIDWatcher.pref) && HIDWatcher.allowed && connected && supported
        if want, let pid = selected?.pid {
            if hid.onInput == nil { hid.onInput = { [weak self] page, usage, down in self?.pressHID(page, usage, down) } }
            hid.start(pid: Int(pid))
        } else if hid.running {
            hid.stop()
        }
        if readingMouse != hid.running { readingMouse = hid.running }
    }

    /// A signal from the mouse: a click, a key or a media key. Finds the button set to send it.
    private func pressHID(_ page: UInt32, _ usage: UInt32, _ down: Bool) {
        let actions = MouseButton.allCases.map { ($0, config.actions[$0] ?? $0.factory) }
        var b: MouseButton?
        switch page {
        case 0x09:
            b = actions.first { $0.1.clickNumber == UInt8(clamping: usage) }?.0
            if b == nil, !(info?.canRemap ?? false) { b = [1: .left, 2: .right, 3: .middle, 4: .back, 5: .forward][Int(usage)] }
        case 0x07:
            guard usage >= 0x04, usage < 0xE0 else { return } // modifier keys come along with the key itself
            b = actions.first { $0.1.keyUsage == UInt8(clamping: usage) }?.0
        case 0x0C:
            b = actions.first { $0.1.mediaUsage == UInt16(clamping: usage) }?.0
        default: break
        }
        guard let b else { return }
        if down {
            flashTask?.cancel()
            pressed = b
        } else if pressed == b {
            flash(b, after: 0.12)
        }
    }

    /// Lights a button briefly (the DPI button sends no click, so it only gets this).
    private func flash(_ b: MouseButton, after: Double = 0.45) {
        flashTask?.cancel()
        pressed = b
        flashTask = Task {
            try? await Task.sleep(for: .seconds(after))
            if !Task.isCancelled, pressed == b { pressed = nil }
        }
    }

    /// Picks another plugged-in mouse.
    func select(_ f: Found) {
        guard f != selected else { return }
        pending.values.forEach { $0.cancel() }
        pending = [:]
        selected = f
        UserDefaults.standard.set(Int(f.pid), forKey: "lastPid")
        open()
    }

    private func open() {
        let f = selected
        loaded = false; error = nil; extras = Extras(); firmware = ""
        edits += 1
        inFlight += 1
        Task {
            let r = await onQueue { () -> Device? in
                guard let f, let info = f.info else { return nil }
                return Device(pid: f.pid, id: f.id, info: info)
            }
            inFlight -= 1
            guard f == selected else { return }
            device = (try? r.get()) ?? nil
            if device != nil { reload() } else if f?.info != nil { error = "Could not open the mouse." }
        }
    }

    /// Notices plugging and unplugging, and follows the DPI button on the mouse.
    private func tick() {
        guard inFlight == 0, pending.isEmpty else { return }
        updateHID()
        let now = Found.scan()
        if now != found { found = now }
        if let s = selected, now.contains(s) {
            connected = true
        } else {
            // Prefer the mouse used last time, then any supported one.
            let last = UserDefaults.standard.integer(forKey: "lastPid")
            let pick = now.first { Int($0.pid) == last && $0.info != nil } ?? now.first { $0.info != nil } ?? now.first
            device = nil
            selected = pick
            connected = pick != nil
            loaded = false
            if pick != nil { open() }
            return
        }
        guard let device, loaded else { return }
        // In the background it keeps following the DPI button only for the on-screen indicator.
        guard NSApp?.isActive == true || Pref.flag(Pref.dpiHUD) else { return }
        let seen = edits
        Task {
            let r = await onQueue { (try Mouse.stages(device), try Mouse.liveDPI(device)) }
            guard seen == edits, case .success((var s, let live)) = r else { return }
            if s.dpi[s.active] != live, let i = s.dpi.firstIndex(of: live) { s.active = i }
            let pressed = s.dpi == config.stages.dpi && s.active != config.stages.active // the DPI button on the mouse
            if s != config.stages { config.stages = s }
            if pressed { flash(.dpi) }
            if pressed, Pref.flag(Pref.dpiHUD) { DPIIndicator.shared.show(dpi: s.dpi[s.active], stage: s.active, of: s.dpi.count) }
        }
    }

    /// The lighting a mouse can't report is remembered per model.
    private var rememberKey: String { "config.\(selected?.pid ?? 0)" }
    private func remember() {
        if let d = try? JSONEncoder().encode(config) { UserDefaults.standard.set(d, forKey: rememberKey) }
    }
    private var remembered: Config? {
        UserDefaults.standard.data(forKey: rememberKey).flatMap { try? JSONDecoder().decode(Config.self, from: $0) }
    }

    func reload() {
        guard let device else { return }
        let seen = edits
        let saved = remembered
        inFlight += 1
        Task {
            let r = await onQueue { (try? Mouse.firmware(device), try Mouse.config(device, remembered: saved), Mouse.extras(device)) }
            inFlight -= 1
            guard seen == edits, device === self.device else { return }
            switch r {
            case .success(let (f, c, e)):
                firmware = f ?? ""
                config = c
                extras = e
                if !loaded { error = nil }
                loaded = true
            case .failure(let e): error = e.localizedDescription
            }
        }
    }

    /// Writes after a short pause, so dragging a slider saves once instead of hundreds of times.
    private func write(_ key: String, delay: Double = 0, _ work: @escaping (Device) throws -> Void) {
        guard let device else { return }
        edits += 1
        pending[key]?.cancel()
        pending[key] = Task {
            if delay > 0 { try? await Task.sleep(for: .seconds(delay)) }
            if Task.isCancelled { return }
            pending[key] = nil
            inFlight += 1
            let r = await onQueue { try work(device) }
            inFlight -= 1
            switch r {
            case .success: error = nil; remember()
            case .failure(let e):
                error = e.localizedDescription
                if pending.isEmpty, self.device === device { reload() }
            }
        }
    }

    func setPoll(_ hz: Int) { config.poll = hz; write("poll") { try Mouse.setPollRate($0, hz) } }

    func setStages(_ s: Stages) { config.stages = s; write("dpi", delay: 0.25) { try Mouse.setStages($0, s) } }

    func lighting(_ z: Zone) -> Lighting { config.light(z, main: info?.mainZone) }
    func brightness(_ z: Zone) -> Int { config.bright(z, main: info?.mainZone) }

    func setBrightness(_ v: Int, zone z: Zone) {
        if z == info?.mainZone { config.brightness = v } else { config.zoneBrightness[z] = v }
        write("brightness.\(z.rawValue)", delay: 0.2) { try Mouse.setBrightness($0, z, v) }
    }

    func setLighting(_ l: Lighting, zone z: Zone) {
        if z == info?.mainZone { config.lighting = l } else { config.zones[z] = l }
        write("lighting.\(z.rawValue)", delay: 0.2) { try Mouse.setLighting($0, z, l) }
    }

    /// A left click change waiting to be kept. Without a yes it changes back, so a bad choice can't leave you unable to click.
    struct LeftCheck: Equatable { var previous: Action; var deadline: Date }
    @Published private(set) var leftCheck: LeftCheck?
    static let leftCheckSeconds = 15.0
    private var leftTimer: Task<Void, Never>?

    func setAction(_ a: Action, for b: MouseButton) {
        let before = config.actions[b] ?? b.factory
        config.actions[b] = a
        write("button\(b.rawValue)") { try Mouse.setAction($0, a, for: b) }
        if b == .left { checkLeft(before: before) }
    }

    private func checkLeft(before: Action) {
        let now = config.actions[.left] ?? MouseButton.left.factory
        let previous = leftCheck?.previous ?? before
        guard now != previous, now != MouseButton.left.factory else { cancelLeftCheck(); return }
        leftCheck = LeftCheck(previous: previous, deadline: Date().addingTimeInterval(Self.leftCheckSeconds))
        NSApp?.activate()
        leftTimer?.cancel()
        leftTimer = Task {
            try? await Task.sleep(for: .seconds(Self.leftCheckSeconds))
            if !Task.isCancelled { revertLeft() }
        }
    }

    private func cancelLeftCheck() { leftTimer?.cancel(); leftTimer = nil; leftCheck = nil }

    func keepLeft() { cancelLeftCheck() }

    func revertLeft() {
        guard let c = leftCheck else { return }
        cancelLeftCheck()
        config.actions[.left] = c.previous
        write("button\(MouseButton.left.rawValue)") { try Mouse.setAction($0, c.previous, for: .left) }
    }

    func setIdle(minutes: Int) { extras.idleMinutes = minutes; write("idle", delay: 0.3) { try Mouse.setIdle($0, minutes: minutes) } }
    func setLowBattery(percent: Int) { extras.lowBattery = percent; write("low", delay: 0.3) { try Mouse.setLowBattery($0, percent: percent) } }
    func setFreeSpin(_ on: Bool) { extras.freeSpin = on; write("spin") { try Mouse.setFreeSpin($0, on) } }
    func setScrollAcceleration(_ on: Bool) { extras.scrollAcceleration = on; write("accel") { try Mouse.setScrollAcceleration($0, on) } }
    func setSmartReel(_ on: Bool) { extras.smartReel = on; write("reel") { try Mouse.setSmartReel($0, on) } }

    // MARK: Profiles

    /// The saved profile that matches the mouse right now. Switching DPI stage does not count as a change.
    var currentProfile: Profile? {
        profiles.first { p in
            var c = p.config
            c.stages.active = config.stages.active
            return c == config
        }
    }

    func apply(_ c: Config) {
        pending.values.forEach { $0.cancel() }
        pending = [:]
        let leftBefore = config.actions[.left] ?? MouseButton.left.factory
        config = c
        if info?.canRemap == true { checkLeft(before: leftBefore) }
        write("all") { try Mouse.apply($0, c) }
    }

    /// Saves the current settings. An existing profile with the same name is updated.
    func saveProfile(named raw: String) {
        let name = raw.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !name.isEmpty else { return }
        if let p = profiles.first(where: { $0.name.caseInsensitiveCompare(name) == .orderedSame }),
           let i = allProfiles.firstIndex(where: { $0.id == p.id }) {
            allProfiles[i].config = config
        } else {
            allProfiles.append(Profile(name: name, config: config, pid: Int(selected?.pid ?? 0x008A)))
        }
        store()
    }

    func update(_ p: Profile) {
        guard let i = allProfiles.firstIndex(where: { $0.id == p.id }) else { return }
        allProfiles[i].config = config
        store()
    }

    func rename(_ p: Profile, to raw: String) {
        let name = raw.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !name.isEmpty, let i = allProfiles.firstIndex(where: { $0.id == p.id }) else { return }
        allProfiles[i].name = unique(name, except: p.id)
        store()
    }

    func duplicate(_ p: Profile) {
        guard let i = allProfiles.firstIndex(where: { $0.id == p.id }) else { return }
        allProfiles.insert(Profile(name: unique(p.name + " copy"), config: p.config, pid: p.pid), at: i + 1)
        store()
    }

    func export(_ p: Profile, to url: URL) {
        let enc = JSONEncoder()
        enc.outputFormatting = [.prettyPrinted, .sortedKeys]
        do { try enc.encode(p).write(to: url, options: .atomic) } catch { self.error = "Could not save the profile: \(error.localizedDescription)" }
    }

    func importProfile(from url: URL) {
        do {
            var p = try JSONDecoder().decode(Profile.self, from: Data(contentsOf: url))
            p.id = UUID()
            p.name = unique(p.name)
            if p.model != Int(selected?.pid ?? 0x008A) {
                let other = MouseInfo.find(UInt16(p.model))?.name ?? "another mouse"
                self.error = "“\(p.name)” was saved for \(other). It's in the list for that mouse."
            }
            allProfiles.append(p)
            store()
        } catch { self.error = "“\(url.lastPathComponent)” is not a mouse profile." }
    }

    /// A name no other profile has: "Gaming", then "Gaming 2", "Gaming 3"…
    private func unique(_ name: String, except id: UUID? = nil) -> String {
        let taken = Set(profiles.filter { $0.id != id }.map { $0.name.lowercased() })
        if !taken.contains(name.lowercased()) { return name }
        var n = 2
        while taken.contains("\(name) \(n)".lowercased()) { n += 1 }
        return "\(name) \(n)"
    }

    func delete(_ p: Profile) {
        allProfiles.removeAll { $0.id == p.id }
        store()
    }

    private func store() {
        if let d = try? JSONEncoder().encode(allProfiles) { UserDefaults.standard.set(d, forKey: "profiles") }
    }
}
