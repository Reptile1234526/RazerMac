import AppKit

/// Tester builds carry an end date in Info.plist (RZBetaExpires, yyyy-mm-dd). Other builds have none and never expire.
enum Beta {
    static let lastDay: Date? = {
        guard let s = Bundle.main.object(forInfoDictionaryKey: "RZBetaExpires") as? String, !s.isEmpty else { return nil }
        let f = DateFormatter()
        f.locale = Locale(identifier: "en_US_POSIX")
        f.dateFormat = "yyyy-MM-dd"
        return f.date(from: s)
    }()

    /// The app works through the whole of its last day.
    static var expired: Bool {
        guard let d = lastDay, let end = Calendar.current.date(byAdding: .day, value: 1, to: d) else { return false }
        return Date() >= end
    }

    static var note: String {
        guard let d = lastDay else { return "" }
        return "Test version. Works until \(d.formatted(date: .long, time: .omitted))."
    }

    /// Says the test version is over, then quits.
    @MainActor static func stop() -> Never {
        let app = NSApplication.shared
        app.setActivationPolicy(.regular)
        app.activate()
        let alert = NSAlert()
        alert.messageText = "This test version of RazerMac has expired"
        alert.informativeText = "Thank you for testing. Ask whoever invited you for a newer version. Settings already saved on your mouse stay there."
        alert.addButton(withTitle: "Quit")
        alert.runModal()
        exit(0)
    }
}
