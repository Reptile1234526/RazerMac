import SwiftUI

/// Newer SDKs turn `@State` into a macro that needs full Xcode. Naming the property
/// wrapper through an alias keeps this building with the Command Line Tools alone.
typealias ViewState<Value> = SwiftUI.State<Value>

@main
enum Main {
    static func main() {
        if CommandLine.arguments.contains("--selftest") { exit(runSelfTest()) }
        if let i = CommandLine.arguments.firstIndex(of: "--snapshot"), i + 1 < CommandLine.arguments.count {
            let a = CommandLine.arguments
            let tab = i + 2 < a.count ? Tab(rawValue: a[i + 2]) : nil
            exit(MainActor.assumeIsolated { runSnapshot(to: a[i + 1], tab: tab ?? .performance) })
        }
        if let i = CommandLine.arguments.firstIndex(of: "--icon"), i + 1 < CommandLine.arguments.count {
            let path = CommandLine.arguments[i + 1]
            exit(MainActor.assumeIsolated { writeIcon(to: path) })
        }
        ViperMiniApp.main()
    }
}

final class AppDelegate: NSObject, NSApplicationDelegate {
    func applicationShouldTerminateAfterLastWindowClosed(_ app: NSApplication) -> Bool { true }
}

struct ViperMiniApp: App {
    @NSApplicationDelegateAdaptor(AppDelegate.self) private var delegate
    @StateObject private var model = Model()
    var body: some Scene {
        Window("Viper Mini", id: "main") {
            ContentView().environmentObject(model).frame(width: 740, height: 500)
        }
        .windowResizability(.contentSize)
    }
}

enum Tab: String, CaseIterable, Identifiable {
    case performance = "Performance", lighting = "Lighting", buttons = "Buttons"
    var id: String { rawValue }
}

struct ContentView: View {
    @EnvironmentObject var model: Model
    @ViewState var tab = Tab.performance
    @ViewState private var hovered: MouseButton?

    var body: some View {
        if !model.connected {
            ContentUnavailableView("No Viper Mini found", systemImage: "computermouse",
                                   description: Text("Plug the mouse in and it will show up here."))
        } else if !model.loaded {
            VStack(spacing: 12) {
                ProgressView()
                if let e = model.error { Text(e).foregroundStyle(.secondary) }
            }.frame(maxWidth: .infinity, maxHeight: .infinity)
        } else {
            HStack(spacing: 0) {
                VStack(spacing: 14) {
                    ProfileMenu()
                    MouseView(lighting: model.config.lighting, brightness: model.config.brightness,
                              highlight: tab == .buttons ? hovered : nil)
                        .frame(height: 300).frame(maxHeight: .infinity)
                    Text("\(String(model.config.stages.dpi[model.config.stages.active])) DPI · \(String(model.config.poll)) Hz")
                        .font(.headline).monospacedDigit()
                    Text("Firmware \(model.firmware)").font(.caption).foregroundStyle(.secondary)
                }
                .padding(20).frame(width: 240)
                Divider()
                VStack(spacing: 0) {
                    Picker("Section", selection: $tab) { ForEach(Tab.allCases) { Text($0.rawValue).tag($0) } }
                        .pickerStyle(.segmented).labelsHidden().padding([.horizontal, .top], 20)
                    if let e = model.error {
                        Label(e, systemImage: "exclamationmark.triangle.fill").foregroundStyle(.red)
                            .font(.callout).padding(.top, 10)
                    }
                    Form {
                        switch tab {
                        case .performance: PerformanceSections()
                        case .lighting: LightingSection()
                        case .buttons: ButtonsSection(hovered: $hovered)
                        }
                    }.formStyle(.grouped).scrollContentBackground(.hidden)
                }
            }
            .background(Color(nsColor: .windowBackgroundColor))
        }
    }
}

struct ProfileMenu: View {
    @EnvironmentObject var model: Model
    @ViewState private var naming = false
    @ViewState private var name = ""
    @ViewState private var deleting: Profile?
    @ViewState private var resetting = false

    var body: some View {
        Menu(model.currentProfile?.name ?? "Unsaved settings") {
            ForEach(model.profiles) { p in
                Button { model.apply(p.config) } label: {
                    if p.id == model.currentProfile?.id { Label(p.name, systemImage: "checkmark") } else { Text(p.name) }
                }
            }
            if !model.profiles.isEmpty { Divider() }
            Button("Save as profile…") { name = ""; naming = true }
            if !model.profiles.isEmpty {
                Menu("Update with current settings") {
                    ForEach(model.profiles) { p in Button(p.name) { model.saveProfile(named: p.name) } }
                }
                Menu("Delete") { ForEach(model.profiles) { p in Button(p.name) { deleting = p } } }
            }
            Divider()
            Button("Reset mouse to defaults…") { resetting = true }
        }
        .accessibilityLabel("Profile")
        .alert("Save as profile", isPresented: $naming) {
            TextField("Name", text: $name)
            Button("Save") { model.saveProfile(named: name) }
            Button("Cancel", role: .cancel) {}
        } message: { Text("Saves DPI, polling rate, lighting and buttons. Using an existing name replaces that profile.") }
        .alert("Delete “\(deleting?.name ?? "")”?", isPresented: Binding(get: { deleting != nil }, set: { if !$0 { deleting = nil } }),
               presenting: deleting) { p in
            Button("Delete", role: .destructive) { model.delete(p) }
            Button("Cancel", role: .cancel) {}
        } message: { _ in Text("The settings on the mouse stay as they are.") }
        .alert("Reset the mouse to defaults?", isPresented: $resetting) {
            Button("Reset", role: .destructive) { model.apply(Config()) }
            Button("Cancel", role: .cancel) {}
        } message: { Text("This replaces the DPI, polling rate, lighting and button settings on the mouse. Saved profiles are kept.") }
    }
}

struct PerformanceSections: View {
    @EnvironmentObject var model: Model
    var body: some View {
        Section {
            ForEach(model.config.stages.dpi.indices, id: \.self) { StageRow(index: $0) }
            if model.config.stages.dpi.count < 5 {
                Button("Add stage", systemImage: "plus") {
                    var s = model.config.stages
                    s.dpi.append(min((s.dpi.last ?? 800) + 400, 8500))
                    model.setStages(s)
                }
            }
        } header: { Text("DPI stages") } footer: {
            Text("The DPI button on the mouse steps through these.")
                .font(.footnote).foregroundStyle(.secondary).frame(maxWidth: .infinity, alignment: .leading)
        }
        Section {
            Picker("Polling rate", selection: Binding(get: { model.config.poll }, set: model.setPoll)) {
                ForEach([125, 500, 1000], id: \.self) { Text("\(String($0)) Hz").tag($0) }
            }.pickerStyle(.segmented)
            LabeledContent("Pointer speed and acceleration") {
                Button("Open Mac settings") {
                    NSWorkspace.shared.open(URL(string: "x-apple.systempreferences:com.apple.Mouse-Settings.extension")!)
                }
            }
        }
    }
}

struct StageRow: View {
    @EnvironmentObject var model: Model
    let index: Int
    @ViewState private var text = ""
    @FocusState private var editing: Bool

    private var value: Int { index < model.config.stages.dpi.count ? model.config.stages.dpi[index] : 800 }

    private func set(_ v: Int) {
        guard index < model.config.stages.dpi.count else { return }
        var s = model.config.stages
        s.dpi[index] = min(max(v, Mouse.dpiRange.lowerBound), Mouse.dpiRange.upperBound)
        if s != model.config.stages { model.setStages(s) }
    }

    private func commit() {
        if let v = Int(text) { set(v) }
        text = String(value)
    }

    var body: some View {
        let active = model.config.stages.active == index
        HStack(spacing: 10) {
            Button {
                var s = model.config.stages
                s.active = index
                model.setStages(s)
            } label: {
                Image(systemName: active ? "largecircle.fill.circle" : "circle")
                    .foregroundStyle(active ? Color.accentColor : .secondary)
            }
            .buttonStyle(.plain)
            .accessibilityLabel("Use stage \(index + 1)")
            .accessibilityAddTraits(active ? .isSelected : [])
            // Logarithmic, so the commonly used low values are not squeezed into one end
            Slider(value: Binding(get: { log2(Double(value)) }, set: { set(Int((pow(2, $0) / 50).rounded()) * 50) }),
                   in: log2(100)...log2(8500))
                .labelsHidden()
                .accessibilityLabel("Stage \(index + 1) DPI").accessibilityValue("\(value)")
            TextField("DPI", text: $text)
                .labelsHidden().textFieldStyle(.roundedBorder).multilineTextAlignment(.trailing)
                .monospacedDigit().frame(width: 64).focused($editing).onSubmit(commit)
            Button {
                var s = model.config.stages
                s.dpi.remove(at: index)
                if s.active > index || s.active >= s.dpi.count { s.active -= 1 }
                model.setStages(s)
            } label: { Image(systemName: "minus.circle") }
                .buttonStyle(.plain).foregroundStyle(.secondary)
                .disabled(model.config.stages.dpi.count == 1)
                .accessibilityLabel("Remove stage \(index + 1)")
        }
        .onAppear { text = String(value) }
        .onChange(of: value) { _, v in if !editing { text = String(v) } }
        .onChange(of: editing) { _, now in if !now { commit() } }
    }
}

struct LightingSection: View {
    @EnvironmentObject var model: Model

    private func bind<T>(_ key: WritableKeyPath<Lighting, T>) -> Binding<T> {
        Binding(get: { model.config.lighting[keyPath: key] }, set: { v in
            var l = model.config.lighting
            l[keyPath: key] = v
            model.setLighting(l)
        })
    }

    private func color(_ key: WritableKeyPath<Lighting, RGB>) -> Binding<Color> {
        Binding(get: { model.config.lighting[keyPath: key].swiftUI }, set: { new in
            guard let c = NSColor(new).usingColorSpace(.sRGB) else { return }
            func byte(_ v: CGFloat) -> UInt8 { UInt8((min(max(v, 0), 1) * 255).rounded()) }
            let rgb = RGB(r: byte(c.redComponent), g: byte(c.greenComponent), b: byte(c.blueComponent))
            if rgb != model.config.lighting[keyPath: key] { bind(key).wrappedValue = rgb }
        })
    }

    private static let swatches: [(String, RGB)] = [
        ("Red", RGB(r: 255, g: 0, b: 0)), ("Orange", RGB(r: 255, g: 90, b: 0)), ("Yellow", RGB(r: 255, g: 210, b: 0)),
        ("Green", RGB(r: 0, g: 255, b: 0)), ("Cyan", RGB(r: 0, g: 255, b: 255)), ("Blue", RGB(r: 0, g: 0, b: 255)),
        ("Purple", RGB(r: 150, g: 0, b: 255)), ("Pink", RGB(r: 255, g: 0, b: 130)), ("White", RGB(r: 255, g: 255, b: 255)),
    ]

    private func colorRow(_ title: String, _ key: WritableKeyPath<Lighting, RGB>) -> some View {
        LabeledContent(title) {
            HStack(spacing: 7) {
                ForEach(Self.swatches, id: \.0) { name, rgb in
                    let on = model.config.lighting[keyPath: key] == rgb
                    Button { bind(key).wrappedValue = rgb } label: {
                        Circle().fill(rgb.swiftUI).frame(width: 18, height: 18)
                            .overlay(Circle().stroke(Color.primary.opacity(on ? 1 : 0.2), lineWidth: on ? 2 : 1))
                    }
                    .buttonStyle(.plain).help(name).accessibilityLabel(name).accessibilityAddTraits(on ? .isSelected : [])
                }
                ColorPicker("Custom \(title.lowercased())", selection: color(key), supportsOpacity: false).labelsHidden()
            }
        }
    }

    var body: some View {
        let effect = model.config.lighting.effect
        Section {
            Picker("Effect", selection: bind(\.effect)) { ForEach(Effect.allCases) { Text($0.rawValue).tag($0) } }
            if effect.usesColor { colorRow("Color", \.color) }
            if effect == .breathingDual { colorRow("Second color", \.color2) }
            if effect == .reactive {
                Picker("Glow after a click", selection: bind(\.speed)) {
                    Text("Shortest").tag(1); Text("Short").tag(2); Text("Long").tag(3); Text("Longest").tag(4)
                }
            }
            if effect != .off {
                LabeledContent("Brightness") {
                    HStack {
                        Slider(value: Binding(get: { Double(model.config.brightness) }, set: { model.setBrightness(Int($0.rounded())) }), in: 0...255)
                            .labelsHidden().accessibilityLabel("Brightness")
                        Text("\(Int((Double(model.config.brightness) / 255 * 100).rounded()))%")
                            .monospacedDigit().frame(width: 44, alignment: .trailing)
                    }
                }
            }
        }
    }
}

struct ButtonsSection: View {
    @EnvironmentObject var model: Model
    @Binding var hovered: MouseButton?
    @ViewState private var recording: MouseButton?

    var body: some View {
        Section {
            ForEach(MouseButton.allCases) { b in
                let current = model.config.actions[b] ?? b.factory
                LabeledContent(b.name) {
                    Menu(current.name) {
                        ForEach(Action.groups, id: \.0) { group in
                            Menu(group.0) {
                                ForEach(group.1, id: \.1) { item in
                                    Button(item.0) { model.setAction(item.1, for: b) }
                                }
                            }
                        }
                        Button("Record shortcut…") { recording = b }
                        Button("Disabled") { model.setAction(.disabled, for: b) }
                        Divider()
                        Button("Reset to default") { model.setAction(b.factory, for: b) }
                    }.fixedSize()
                }
                .contentShape(Rectangle())
                .onHover { inside in
                    if inside { hovered = b } else if hovered == b { hovered = nil }
                }
            }
        } footer: {
            Text("Left click can't be changed, so you always have a way to click.")
                .font(.footnote).foregroundStyle(.secondary).frame(maxWidth: .infinity, alignment: .leading)
        }
        .sheet(item: $recording) { b in
            RecordSheet(button: b) { a in
                if let a { model.setAction(a, for: b) }
                recording = nil
            }
        }
    }
}

struct RecordSheet: View {
    let button: MouseButton
    let done: (Action?) -> Void
    @ViewState private var captured: Action?
    @ViewState private var unsupported = false
    @ViewState private var monitor: Any?

    var body: some View {
        VStack(spacing: 16) {
            Text("Press the keys for “\(button.name)”").font(.headline)
            Text(captured?.name ?? (unsupported ? "That key can't be used" : "Waiting for a key…"))
                .font(.title2).foregroundStyle(captured == nil ? .secondary : .primary).frame(height: 32)
            HStack {
                Button("Cancel") { done(nil) }
                Button("Save") { done(captured) }.buttonStyle(.borderedProminent).disabled(captured == nil)
            }
        }
        .padding(24).frame(width: 340)
        .onAppear {
            monitor = NSEvent.addLocalMonitorForEvents(matching: .keyDown) { e in
                captured = Action(event: e)
                unsupported = captured == nil
                return nil
            }
        }
        .onDisappear { if let monitor { NSEvent.removeMonitor(monitor) } }
    }
}
