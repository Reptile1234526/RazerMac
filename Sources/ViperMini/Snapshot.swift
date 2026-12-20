import SwiftUI

/// `ViperMini --snapshot out.png [Performance|Lighting|Buttons|Profiles|Settings|Indicator]`: draws a view to a file,
/// for checking the layout without screen access. The window ones read the real mouse.
@MainActor
func runSnapshot(to path: String, what: String) -> Int32 {
    let app = NSApplication.shared
    app.setActivationPolicy(.accessory)
    let model = Model()
    let size: NSSize, root: AnyView
    switch what {
    case "Settings": size = NSSize(width: 460, height: 230); root = AnyView(SettingsView())
    case "Indicator": size = NSSize(width: 260, height: 190)
        root = AnyView(DPIIndicatorView(dpi: 1600, stage: 2, count: 5).frame(width: 200, height: 132).padding(30).background(Color(white: 0.5)))
    default:
        UserDefaults.standard.set(Pane(rawValue: what)?.rawValue ?? Pane.performance.rawValue, forKey: Pref.section)
        size = NSSize(width: 820, height: 580); root = AnyView(ContentView().environmentObject(model))
    }
    let view = NSHostingView(rootView: root.frame(width: size.width, height: size.height))
    let window = NSWindow(contentRect: NSRect(x: -3000, y: 0, width: size.width, height: size.height), styleMask: [.titled], backing: .buffered, defer: false)
    window.contentView = view
    window.orderBack(nil)
    let deadline = Date().addingTimeInterval(10)
    while !model.loaded, Date() < deadline, what != "Settings", what != "Indicator" { RunLoop.main.run(until: Date().addingTimeInterval(0.05)) }
    RunLoop.main.run(until: Date().addingTimeInterval(0.8)) // let SwiftUI lay out the loaded form
    guard let rep = view.bitmapImageRepForCachingDisplay(in: view.bounds) else { return 1 }
    view.cacheDisplay(in: view.bounds, to: rep)
    guard let png = rep.representation(using: .png, properties: [:]) else { return 1 }
    do { try png.write(to: URL(fileURLWithPath: path)) } catch { print(error); return 1 }
    print("loaded: \(model.loaded), error: \(model.error ?? "none")")
    return 0
}

/// `ViperMini --icon out.png`: draws the 1024 px app icon. build.sh turns it into an .icns file.
@MainActor
func writeIcon(to path: String) -> Int32 {
    let renderer = ImageRenderer(content: IconView())
    guard let image = renderer.cgImage,
          let png = NSBitmapImageRep(cgImage: image).representation(using: .png, properties: [:]),
          (try? png.write(to: URL(fileURLWithPath: path))) != nil else { return 1 }
    return 0
}
