import SwiftUI

struct Profile: Codable, Identifiable {
    var id = UUID()
    var name: String
    var config: Config
}

@MainActor
final class Model: ObservableObject {
    @Published var connected = false
    @Published var loaded = false
    @Published var error: String?
    @Published var firmware = ""
    @Published var config = Config()
    @Published private(set) var profiles: [Profile] = []

    private let queue = DispatchQueue(label: "mouse")
    private var pending: [String: Task<Void, Never>] = [:]
    private var edits = 0      // bumped on every change, so a stale read never overwrites it
    private var inFlight = 0
    private var timer: Timer?

    init() {
        if let d = UserDefaults.standard.data(forKey: "profiles"),
           let p = try? JSONDecoder().decode([Profile].self, from: d) { profiles = p }
        tick()
        timer = Timer.scheduledTimer(withTimeInterval: 1, repeats: true) { [weak self] _ in
            Task { @MainActor in self?.tick() }
        }
    }

    private func onQueue<T>(_ work: @escaping () throws -> T) async -> Result<T, Error> {
        await withCheckedContinuation { c in queue.async { c.resume(returning: Result(catching: work)) } }
    }

    /// Notices plugging and unplugging, and follows the DPI button on the mouse.
    private func tick() {
        guard inFlight == 0, pending.isEmpty else { return }
        guard Mouse.isConnected else { connected = false; loaded = false; return }
        if !connected || !loaded { connected = true; reload(); return }
        guard NSApp?.isActive == true else { return }
        let seen = edits
        Task {
            let r = await onQueue { (try Mouse.stages(), try Mouse.liveDPI()) }
            guard seen == edits, case .success((var s, let live)) = r else { return }
            if s.dpi[s.active] != live, let i = s.dpi.firstIndex(of: live) { s.active = i }
            if s != config.stages { config.stages = s }
        }
    }

    func reload() {
        let seen = edits
        inFlight += 1
        Task {
            let r = await onQueue { (try Mouse.firmware(), try Mouse.config()) }
            inFlight -= 1
            guard seen == edits else { return }
            switch r {
            case .success(let (f, c)):
                firmware = f
                config = c
                if !loaded { error = nil }
                loaded = true
            case .failure(let e): error = e.localizedDescription
            }
        }
    }

    /// Writes after a short pause, so dragging a slider saves once instead of hundreds of times.
    private func write(_ key: String, delay: Double = 0, _ work: @escaping () throws -> Void) {
        edits += 1
        pending[key]?.cancel()
        pending[key] = Task {
            if delay > 0 { try? await Task.sleep(for: .seconds(delay)) }
            if Task.isCancelled { return }
            pending[key] = nil
            inFlight += 1
            let r = await onQueue(work)
            inFlight -= 1
            switch r {
            case .success: error = nil
            case .failure(let e):
                error = e.localizedDescription
                if pending.isEmpty, Mouse.isConnected { reload() }
            }
        }
    }

    func setPoll(_ hz: Int) { config.poll = hz; write("poll") { try Mouse.setPollRate(hz) } }

    func setStages(_ s: Stages) { config.stages = s; write("dpi", delay: 0.25) { try Mouse.setStages(s) } }

    func setBrightness(_ v: Int) {
        config.brightness = v
        write("brightness", delay: 0.2) { try Mouse.setBrightness(v) }
    }

    func setLighting(_ l: Lighting) {
        config.lighting = l
        write("lighting", delay: 0.2) { try Mouse.setLighting(l) }
    }

    func setAction(_ a: Action, for b: MouseButton) {
        config.actions[b] = a
        write("button\(b.rawValue)") { try Mouse.setAction(a, for: b) }
    }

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
        config = c
        write("all") { try Mouse.apply(c) }
    }

    /// Saves the current settings. An existing profile with the same name is updated.
    func saveProfile(named raw: String) {
        let name = raw.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !name.isEmpty else { return }
        if let i = profiles.firstIndex(where: { $0.name.caseInsensitiveCompare(name) == .orderedSame }) {
            profiles[i].config = config
        } else {
            profiles.append(Profile(name: name, config: config))
        }
        store()
    }

    func delete(_ p: Profile) {
        profiles.removeAll { $0.id == p.id }
        store()
    }

    private func store() {
        if let d = try? JSONEncoder().encode(profiles) { UserDefaults.standard.set(d, forKey: "profiles") }
    }
}
