import SwiftUI

/// The small on-screen panel that shows the new DPI when the DPI button on the mouse is pressed,
/// like the volume and brightness indicators on the Mac. It never takes focus or clicks.
@MainActor
final class DPIIndicator {
    static let shared = DPIIndicator()
    private var panel: NSPanel?
    private var hideWork: DispatchWorkItem?

    func show(dpi: Int, stage: Int, of count: Int) {
        let size = NSSize(width: 200, height: 132)
        let panel = self.panel ?? {
            let p = NSPanel(contentRect: NSRect(origin: .zero, size: size), styleMask: [.borderless, .nonactivatingPanel], backing: .buffered, defer: true)
            p.level = .statusBar
            p.isOpaque = false
            p.backgroundColor = .clear
            p.hasShadow = false
            p.ignoresMouseEvents = true
            p.collectionBehavior = [.canJoinAllSpaces, .fullScreenAuxiliary, .stationary, .ignoresCycle]
            self.panel = p
            return p
        }()
        panel.contentView = NSHostingView(rootView: DPIIndicatorView(dpi: dpi, stage: stage, count: count).frame(width: size.width, height: size.height))
        if let screen = NSScreen.screens.first(where: { $0.frame.contains(NSEvent.mouseLocation) }) ?? NSScreen.main {
            let f = screen.visibleFrame
            panel.setFrameOrigin(NSPoint(x: f.midX - size.width / 2, y: f.minY + 110))
        }
        hideWork?.cancel()
        if !panel.isVisible { panel.alphaValue = 0; panel.orderFrontRegardless() }
        NSAnimationContext.runAnimationGroup { $0.duration = 0.12; panel.animator().alphaValue = 1 }
        let work = DispatchWorkItem { [weak panel] in
            NSAnimationContext.runAnimationGroup({ $0.duration = 0.35; panel?.animator().alphaValue = 0 }, completionHandler: { panel?.orderOut(nil) })
        }
        hideWork = work
        DispatchQueue.main.asyncAfter(deadline: .now() + 1.4, execute: work)
    }
}

struct DPIIndicatorView: View {
    var dpi: Int, stage: Int, count: Int

    var body: some View {
        VStack(spacing: 10) {
            Image(systemName: "computermouse.fill").font(.system(size: 26, weight: .medium)).foregroundStyle(.secondary)
            Text("\(String(dpi)) DPI").font(.system(size: 22, weight: .semibold, design: .rounded)).monospacedDigit()
            HStack(spacing: 5) {
                ForEach(0..<count, id: \.self) { i in
                    Capsule().fill(i == stage ? Color.primary : Color.primary.opacity(0.2)).frame(width: 18, height: 4)
                }
            }
        }
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .background(.regularMaterial, in: RoundedRectangle(cornerRadius: 22, style: .continuous))
        .overlay(RoundedRectangle(cornerRadius: 22, style: .continuous).strokeBorder(Color.primary.opacity(0.08)))
        .accessibilityElement(children: .combine)
        .accessibilityLabel("\(dpi) DPI, stage \(stage + 1) of \(count)")
    }
}
