import AppKit

/// Changing left click asks to be confirmed, and changes back by itself if it isn't (see Model.setAction).
enum MouseButton: UInt8, Codable, CaseIterable, Identifiable {
    case left = 0x01, right = 0x02, middle = 0x03, forward = 0x05, back = 0x04, dpi = 0x60
    var id: UInt8 { rawValue }
    var name: String {
        switch self {
        case .left: return "Left button"
        case .right: return "Right button"
        case .middle: return "Wheel click"
        case .forward: return "Side button, front"
        case .back: return "Side button, rear"
        case .dpi: return "DPI button"
        }
    }
    var factory: Action { self == .dpi ? .dpi(6) : .click(rawValue) }
}

struct Action: Codable, Hashable {
    var bytes: [UInt8]

    init(bytes: [UInt8]) { self.bytes = bytes }
    private init(_ cls: UInt8, _ data: [UInt8]) {
        bytes = [cls, UInt8(data.count)] + data + [UInt8](repeating: 0, count: 5 - data.count)
    }

    static let disabled = Action(0x00, [])
    static func click(_ n: UInt8) -> Action { Action(0x01, [n]) }
    static func key(_ mods: UInt8, _ usage: UInt8) -> Action { Action(0x02, [mods, usage]) }
    static func dpi(_ op: UInt8) -> Action { Action(0x06, [op]) }
    static func media(_ usage: UInt16) -> Action { Action(0x0A, [UInt8(usage >> 8), UInt8(usage & 0xFF)]) }

    static let groups: [(String, [(String, Action)])] = [
        ("Mouse", [
            ("Left click", .click(1)), ("Right click", .click(2)), ("Middle click", .click(3)),
            ("Button 4 (back)", .click(4)), ("Button 5 (forward)", .click(5)),
        ]),
        ("DPI", [("Next DPI stage", .dpi(6)), ("Previous DPI stage", .dpi(7))]),
        ("Mac shortcuts", [
            ("Back (⌘[)", .key(8, 0x2F)), ("Forward (⌘])", .key(8, 0x30)),
            ("Copy (⌘C)", .key(8, 0x06)), ("Paste (⌘V)", .key(8, 0x19)), ("Undo (⌘Z)", .key(8, 0x1D)),
            ("Redo (⇧⌘Z)", .key(10, 0x1D)), ("New tab (⌘T)", .key(8, 0x17)),
            ("Close tab (⌘W)", .key(8, 0x1A)), ("Spotlight (⌘Space)", .key(8, 0x2C)),
            ("Mission Control (⌃↑)", .key(1, 0x52)), ("Space to the left (⌃←)", .key(1, 0x50)),
            ("Space to the right (⌃→)", .key(1, 0x4F)), ("Screenshot area (⇧⌘4)", .key(10, 0x21)),
        ]),
        ("Media", [
            ("Play / pause", .media(0xCD)), ("Next track", .media(0xB5)), ("Previous track", .media(0xB6)),
            ("Volume up", .media(0xE9)), ("Volume down", .media(0xEA)), ("Mute", .media(0xE2)),
        ]),
    ]

    var name: String {
        if bytes[0] == 0 { return "Disabled" }
        for (_, items) in Self.groups { for (n, a) in items where a == self { return n } }
        if bytes[0] == 0x02, let key = HIDKeys.names[bytes[3]] {
            let m = bytes[2]
            return "Shortcut: " + (m & 0x11 != 0 ? "⌃" : "") + (m & 0x44 != 0 ? "⌥" : "")
                + (m & 0x22 != 0 ? "⇧" : "") + (m & 0x88 != 0 ? "⌘" : "") + key
        }
        return "Custom (set elsewhere)"
    }

    /// Turns a key press into a shortcut the mouse can send, or nil if the key is not supported.
    init?(event: NSEvent) {
        guard let usage = HIDKeys.usage[event.keyCode] else { return nil }
        let f = event.modifierFlags
        var m: UInt8 = 0
        if f.contains(.control) { m |= 1 }
        if f.contains(.shift) { m |= 2 }
        if f.contains(.option) { m |= 4 }
        if f.contains(.command) { m |= 8 }
        self = .key(m, usage)
    }
}

enum HIDKeys {
    /// (macOS key code, USB HID usage, label)
    private static let table: [(UInt16, UInt8, String)] = [
        (0, 0x04, "A"), (11, 0x05, "B"), (8, 0x06, "C"), (2, 0x07, "D"), (14, 0x08, "E"), (3, 0x09, "F"),
        (5, 0x0A, "G"), (4, 0x0B, "H"), (34, 0x0C, "I"), (38, 0x0D, "J"), (40, 0x0E, "K"), (37, 0x0F, "L"),
        (46, 0x10, "M"), (45, 0x11, "N"), (31, 0x12, "O"), (35, 0x13, "P"), (12, 0x14, "Q"), (15, 0x15, "R"),
        (1, 0x16, "S"), (17, 0x17, "T"), (32, 0x18, "U"), (9, 0x19, "V"), (13, 0x1A, "W"), (7, 0x1B, "X"),
        (16, 0x1C, "Y"), (6, 0x1D, "Z"),
        (18, 0x1E, "1"), (19, 0x1F, "2"), (20, 0x20, "3"), (21, 0x21, "4"), (23, 0x22, "5"), (22, 0x23, "6"),
        (26, 0x24, "7"), (28, 0x25, "8"), (25, 0x26, "9"), (29, 0x27, "0"),
        (36, 0x28, "Return"), (53, 0x29, "Esc"), (51, 0x2A, "Delete"), (48, 0x2B, "Tab"), (49, 0x2C, "Space"),
        (27, 0x2D, "-"), (24, 0x2E, "="), (33, 0x2F, "["), (30, 0x30, "]"), (42, 0x31, "\\"), (41, 0x33, ";"),
        (39, 0x34, "'"), (50, 0x35, "`"), (43, 0x36, ","), (47, 0x37, "."), (44, 0x38, "/"),
        (122, 0x3A, "F1"), (120, 0x3B, "F2"), (99, 0x3C, "F3"), (118, 0x3D, "F4"), (96, 0x3E, "F5"),
        (97, 0x3F, "F6"), (98, 0x40, "F7"), (100, 0x41, "F8"), (101, 0x42, "F9"), (109, 0x43, "F10"),
        (103, 0x44, "F11"), (111, 0x45, "F12"), (105, 0x68, "F13"), (107, 0x69, "F14"), (113, 0x6A, "F15"),
        (106, 0x6B, "F16"), (64, 0x6C, "F17"), (79, 0x6D, "F18"), (80, 0x6E, "F19"),
        (115, 0x4A, "Home"), (116, 0x4B, "Page Up"), (117, 0x4C, "Forward Delete"), (119, 0x4D, "End"),
        (121, 0x4E, "Page Down"), (124, 0x4F, "→"), (123, 0x50, "←"), (125, 0x51, "↓"), (126, 0x52, "↑"),
    ]
    static let usage = Dictionary(uniqueKeysWithValues: table.map { ($0.0, $0.1) })
    static let names = Dictionary(uniqueKeysWithValues: table.map { ($0.1, $0.2) })
}
