import SwiftUI

/// `ViperMini --snapshot out.png [Performance|Lighting|Buttons]`: draws the window to a file, for checking the layout without screen access.
@MainActor
func runSnapshot(to path: String, tab: Tab) -> Int32 {
    let app = NSApplication.shared
    app.setActivationPolicy(.accessory)
    let model = Model()
    let view = NSHostingView(rootView: ContentView(tab: tab).environmentObject(model).frame(width: 740, height: 500))
    let window = NSWindow(contentRect: NSRect(x: -3000, y: 0, width: 740, height: 500),
                          styleMask: [.titled], backing: .buffered, defer: false)
    window.contentView = view
    window.orderBack(nil)
    let deadline = Date().addingTimeInterval(10)
    while !model.loaded, Date() < deadline { RunLoop.main.run(until: Date().addingTimeInterval(0.05)) }
    RunLoop.main.run(until: Date().addingTimeInterval(0.5)) // let SwiftUI lay out the loaded form
    guard let rep = view.bitmapImageRepForCachingDisplay(in: view.bounds) else { return 1 }
    view.cacheDisplay(in: view.bounds, to: rep)
    guard let png = rep.representation(using: .png, properties: [:]) else { return 1 }
    do { try png.write(to: URL(fileURLWithPath: path)) } catch { print(error); return 1 }
    print("loaded: \(model.loaded), error: \(model.error ?? "none")")
    return model.loaded ? 0 : 1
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
