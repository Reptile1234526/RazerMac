// SPDX-License-Identifier: GPL-2.0-or-later
import Foundation
import IOKit.hid

/// Reads the mouse's own button, key and media signals, so a remapped button can still be shown being pressed.
/// macOS asks for Input Monitoring permission for this, because the mouse also acts as a keyboard.
@MainActor
final class HIDWatcher {
    static let pref = "glowRemapped" // off unless turned on in Settings

    static var allowed: Bool { IOHIDCheckAccess(kIOHIDRequestTypeListenEvent) == kIOHIDAccessTypeGranted }
    /// Shows macOS's permission prompt the first time; afterwards it can only be changed in System Settings.
    @discardableResult static func ask() -> Bool { IOHIDRequestAccess(kIOHIDRequestTypeListenEvent) }

    /// Usage page, usage, pressed.
    var onInput: ((UInt32, UInt32, Bool) -> Void)?
    private var manager: IOHIDManager?
    private(set) var pid: Int?

    func start(pid: Int) {
        guard self.pid != pid || manager == nil else { return }
        stop()
        let m = IOHIDManagerCreate(kCFAllocatorDefault, IOOptionBits(kIOHIDOptionsTypeNone))
        IOHIDManagerSetDeviceMatching(m, [kIOHIDVendorIDKey: 0x1532, kIOHIDProductIDKey: pid] as CFDictionary)
        // Only buttons, keys and media keys; movement and scrolling are never read.
        let pages: [[String: Any]] = [0x09, 0x07, 0x0C].map { [kIOHIDElementUsagePageKey: $0] }
        IOHIDManagerSetInputValueMatchingMultiple(m, pages as CFArray)
        let ctx = Unmanaged.passUnretained(self).toOpaque()
        IOHIDManagerRegisterInputValueCallback(m, { ctx, _, _, value in
            guard let ctx else { return }
            let el = IOHIDValueGetElement(value)
            let page = IOHIDElementGetUsagePage(el), usage = IOHIDElementGetUsage(el)
            let down = IOHIDValueGetIntegerValue(value) != 0
            let me = Unmanaged<HIDWatcher>.fromOpaque(ctx).takeUnretainedValue()
            MainActor.assumeIsolated { me.onInput?(page, usage, down) }
        }, ctx)
        IOHIDManagerScheduleWithRunLoop(m, CFRunLoopGetMain(), CFRunLoopMode.defaultMode.rawValue)
        guard IOHIDManagerOpen(m, IOOptionBits(kIOHIDOptionsTypeNone)) == kIOReturnSuccess else {
            IOHIDManagerUnscheduleFromRunLoop(m, CFRunLoopGetMain(), CFRunLoopMode.defaultMode.rawValue)
            return
        }
        manager = m
        self.pid = pid
    }

    func stop() {
        if let m = manager {
            IOHIDManagerRegisterInputValueCallback(m, nil, nil)
            IOHIDManagerUnscheduleFromRunLoop(m, CFRunLoopGetMain(), CFRunLoopMode.defaultMode.rawValue)
            IOHIDManagerClose(m, IOOptionBits(kIOHIDOptionsTypeNone))
        }
        manager = nil
        pid = nil
    }

    var running: Bool { manager != nil }
}

extension Action {
    /// The key a keyboard-shortcut action sends (HID keyboard usage).
    var keyUsage: UInt8? { bytes.count > 3 && bytes[0] == 0x02 ? bytes[3] : nil }
    /// The media key a media action sends (HID consumer usage).
    var mediaUsage: UInt16? { bytes.count > 3 && bytes[0] == 0x0A ? UInt16(bytes[2]) << 8 | UInt16(bytes[3]) : nil }
    var clickNumber: UInt8? { bytes.count > 2 && bytes[0] == 0x01 ? bytes[2] : nil }
}
