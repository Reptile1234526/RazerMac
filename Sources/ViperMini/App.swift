import SwiftUI
import COpenRazer
import ServiceManagement

/// Newer SDKs turn `@State` into a macro that needs full Xcode. Naming the property
/// wrapper through an alias keeps this building with the Command Line Tools alone.
typealias ViewState<Value> = SwiftUI.State<Value>

let appVersion = "3.4"

@main
enum Main {
    static func main() {
        if CommandLine.arguments.contains("--selftest") { exit(runSelfTest()) }
        // RAZERMAC_SIMULATE=008A,00B6 runs the whole app against simulated mice (for checking screens).
        if let ids = ProcessInfo.processInfo.environment["RAZERMAC_SIMULATE"] {
            let pids = ids.split(separator: ",").compactMap { UInt16($0.trimmingCharacters(in: .whitespaces), radix: 16) }
            orz_simulate(pids, Int32(pids.count), nil)
        }
        if CommandLine.arguments.contains("--probe") { exit(runProbe()) }
        if CommandLine.arguments.contains("--report") { print(testReport(), terminator: ""); exit(0) }
        if let i = CommandLine.arguments.firstIndex(of: "--demo-images"), i + 1 < CommandLine.arguments.count {
            exit(MainActor.assumeIsolated { writeDemoImages(to: CommandLine.arguments[i + 1]) })
        }
        if let i = CommandLine.arguments.firstIndex(of: "--simtest"), i + 1 < CommandLine.arguments.count {
            exit(MainActor.assumeIsolated { runSimTest(into: CommandLine.arguments[i + 1]) })
        }
        if let i = CommandLine.arguments.firstIndex(of: "--snapshot"), i + 1 < CommandLine.arguments.count {
            let a = CommandLine.arguments
            exit(MainActor.assumeIsolated { runSnapshot(to: a[i + 1], what: i + 2 < a.count ? a[i + 2] : "Performance") })
        }
        if let i = CommandLine.arguments.firstIndex(of: "--icon"), i + 1 < CommandLine.arguments.count {
            let path = CommandLine.arguments[i + 1]
            exit(MainActor.assumeIsolated { writeIcon(to: path) })
        }
        if Beta.expired { MainActor.assumeIsolated { Beta.stop() } }
        ViperMiniApp.main()
    }
}

/// Settings kept on this Mac (UserDefaults keys).
enum Pref {
    static let menuBar = "menuBar"   // show the menu bar icon; the app keeps running when its window closes
    static let dpiHUD = "dpiHUD"     // show the DPI on screen when the mouse's DPI button is pressed
    static let section = "section"   // the section last open in the window
    static func flag(_ key: String) -> Bool { UserDefaults.standard.object(forKey: key) as? Bool ?? true }
}

final class AppDelegate: NSObject, NSApplicationDelegate {
    /// The app can stay open for weeks in the menu bar, so a test version checks its date every hour too.
    func applicationDidFinishLaunching(_ notification: Notification) {
        guard Beta.lastDay != nil else { return }
        Timer.scheduledTimer(withTimeInterval: 3600, repeats: true) { _ in
            MainActor.assumeIsolated { if Beta.expired { Beta.stop() } }
        }
    }

    /// With the menu bar icon on, closing the window leaves the app running there (and out of the Dock).
    func applicationShouldTerminateAfterLastWindowClosed(_ app: NSApplication) -> Bool { !Pref.flag(Pref.menuBar) }
}

struct ViperMiniApp: App {
    @NSApplicationDelegateAdaptor(AppDelegate.self) private var delegate
    @StateObject private var model = Model()
    @AppStorage(Pref.menuBar) private var menuBar = true
    @AppStorage(Pref.section) private var section = Pane.performance

    var body: some Scene {
        Window("RazerMac", id: "main") {
            ContentView().environmentObject(model)
                .frame(minWidth: 780, idealWidth: 820, minHeight: 540, idealHeight: 580)
        }
        .defaultSize(width: 820, height: 580)
        .commands {
            CommandGroup(replacing: .appInfo) {
                Button("About RazerMac") { showAbout() }
            }
            CommandGroup(replacing: .help) {
                Button("Copy Test Report") {
                    NSPasteboard.general.clearContents()
                    NSPasteboard.general.setString(testReport(), forType: .string)
                    let alert = NSAlert()
                    alert.messageText = "Test report copied"
                    alert.informativeText = "Paste it into the tester form. It lists your mouse model and what RazerMac could read from it. Serial numbers are left out."
                    alert.runModal()
                }
            }
            CommandGroup(before: .sidebar) {
                ForEach(Array(Pane.allCases.enumerated()), id: \.1) { i, s in
                    Button(s.rawValue) { section = s }.keyboardShortcut(KeyEquivalent(Character(String(i + 1))))
                }
                Divider()
            }
        }

        Settings { SettingsView() }

        MenuBarExtra("RazerMac", systemImage: "computermouse.fill", isInserted: $menuBar) {
            MenuBarMenu().environmentObject(model)
        }
    }
}

func showAbout() {
    NSApp.activate()
    NSApp.orderFrontStandardAboutPanel(options: [
        .applicationName: "RazerMac",
        .applicationVersion: appVersion,
        .version: "",
        .credits: NSAttributedString(string: "Settings for Razer mice on Mac: DPI, polling rate, lighting, battery and buttons.\nBuilt on OpenRazer (GPL-2.0-or-later). Not affiliated with or endorsed by Razer." + (Beta.lastDay == nil ? "" : "\n\n" + Beta.note),
                                     attributes: [.font: NSFont.systemFont(ofSize: 11), .foregroundColor: NSColor.secondaryLabelColor]),
    ])
}

enum Pane: String, CaseIterable, Identifiable {
    case performance = "Performance", lighting = "Lighting", buttons = "Buttons", power = "Power", profiles = "Profiles"

    /// The sections this mouse has.
    static func list(for info: MouseInfo?) -> [Pane] {
        guard let i = info else { return [] }
        return allCases.filter {
            switch $0 {
            case .lighting: return !i.zoneList.isEmpty
            case .buttons: return i.canRemap
            case .power: return i.hasPower
            default: return true
            }
        }
    }
    var id: String { rawValue }
    var icon: String {
        switch self {
        case .performance: return "gauge.with.dots.needle.67percent"
        case .lighting: return "lightbulb.max"
        case .buttons: return "computermouse"
        case .power: return "battery.75percent"
        case .profiles: return "square.stack"
        }
    }
    var tint: Color {
        switch self {
        case .performance: return .blue
        case .lighting: return .pink
        case .buttons: return .indigo
        case .power: return .green
        case .profiles: return .teal
        }
    }
    /// The colored icon tile System Settings uses for its sections.
    func tile(_ size: CGFloat) -> some View {
        Image(systemName: icon).font(.system(size: size * 0.52, weight: .semibold)).foregroundStyle(.white)
            .frame(width: size, height: size)
            .background(tint.gradient, in: RoundedRectangle(cornerRadius: size * 0.24, style: .continuous))
    }
    var subtitle: String {
        switch self {
        case .performance: return "Sensitivity and how often the mouse reports to the Mac."
        case .lighting: return "Colors and effects. Saved on the mouse, so they stay the same on any computer."
        case .buttons: return "What each button does. Saved on the mouse."
        case .power: return "Battery, and when the mouse goes to sleep to save it."
        case .profiles: return "Saved sets of all settings. Picking one writes it to the mouse."
        }
    }
}

struct ContentView: View {
    @EnvironmentObject var model: Model
    @AppStorage(Pref.section) private var section = Pane.performance
    @AppStorage(Pref.menuBar) private var menuBar = true
    @ViewState private var hovered: MouseButton?

    var body: some View {
        NavigationSplitView {
            Sidebar(section: $section, highlight: model.pressed ?? (section == .buttons ? hovered : nil))
                .onChange(of: model.selected) { _, _ in
                    if !Pane.list(for: model.info).contains(section) { section = .performance }
                }
                .navigationSplitViewColumnWidth(min: 230, ideal: 240, max: 280)
        } detail: {
            detail
                .navigationTitle(section.rawValue)
                .navigationSubtitle(model.connected && model.loaded ? "\(String(model.liveDPI)) DPI · \(String(model.config.poll)) Hz" : "")
                .toolbar {
                    if model.loaded {
                        ToolbarItem(placement: .primaryAction) { ProfileMenu { section = .profiles } }
                    }
                }
        }
        .sheet(isPresented: Binding(get: { model.leftCheck != nil }, set: { if !$0 { model.keepLeft() } })) { LeftCheckSheet() }
        .onAppear { NSApp.setActivationPolicy(.regular) }
        .onDisappear { if menuBar { NSApp.setActivationPolicy(.accessory) } }
    }

    @ViewBuilder private var detail: some View {
        if !model.connected {
            ContentUnavailableView {
                Label("No Razer mouse connected", systemImage: "cable.connector")
            } description: {
                Text("Plug in the mouse, or its wireless receiver. It shows up here right away.")
            }
        } else if !model.supported {
            ContentUnavailableView {
                Label("This device isn't supported yet", systemImage: "questionmark.circle")
            } description: {
                Text("\(model.deviceName) isn't in the list of supported mice. Keyboards, headsets and other devices aren't supported yet.")
            }
        } else if !model.loaded {
            VStack(spacing: 12) {
                ProgressView()
                Text(model.error ?? "Reading the mouse…").foregroundStyle(.secondary)
            }.frame(maxWidth: .infinity, maxHeight: .infinity)
        } else {
            Form {
                SwiftUI.Section {
                    HStack(spacing: 14) {
                        section.tile(42)
                        VStack(alignment: .leading, spacing: 2) {
                            Text(section.rawValue).font(.title3.weight(.semibold))
                            Text(section.subtitle).font(.callout).foregroundStyle(.secondary)
                        }
                    }
                    .padding(.vertical, 4)
                    .accessibilityElement(children: .combine)
                }
                if let e = model.error {
                    SwiftUI.Section { Label(e, systemImage: "exclamationmark.triangle.fill").foregroundStyle(.red) }
                }
                switch section {
                case .performance: PerformanceSections()
                case .lighting: LightingSection()
                case .buttons: ButtonsSection(hovered: $hovered)
                case .power: PowerSection()
                case .profiles: ProfilesSection()
                }
            }
            .formStyle(.grouped)
        }
    }
}

/// The device panel and the section list, like the sidebar in System Settings.
struct Sidebar: View {
    @EnvironmentObject var model: Model
    @Binding var section: Pane
    var highlight: MouseButton?

    var body: some View {
        VStack(spacing: 0) {
            VStack(spacing: 10) {
                DeviceImage(info: model.info, lighting: model.loaded ? model.config.lighting : Lighting(effect: .off),
                            brightness: model.loaded ? model.config.brightness : 0, highlight: highlight)
                    .frame(height: 170)
                    .opacity(model.connected && model.supported ? 1 : 0.35)
                VStack(spacing: 3) {
                    if model.found.count > 1 {
                        Menu {
                            ForEach(model.found) { f in
                                Button { model.select(f) } label: {
                                    if f == model.selected { Label(f.name, systemImage: "checkmark") } else { Text(f.name) }
                                }
                            }
                        } label: { Text(model.deviceName).font(.headline) }
                            .menuStyle(.borderlessButton).fixedSize()
                            .help("Choose which mouse to set up")
                    } else {
                        Text(model.deviceName).font(.headline).lineLimit(2).multilineTextAlignment(.center)
                    }
                    HStack(spacing: 5) {
                        Circle().fill(model.connected ? Color.green : Color.secondary).frame(width: 7, height: 7)
                        Text(status).monospacedDigit()
                    }
                    .font(.caption).foregroundStyle(.secondary)
                }
                .padding(.horizontal, 12)
            }
            .padding(.top, 18).padding(.bottom, 14).frame(maxWidth: .infinity)
            .accessibilityElement(children: .combine)

            List(selection: Binding(get: { section }, set: { if let s = $0 { section = s } })) {
                ForEach(Pane.list(for: model.info)) { s in
                    Label { Text(s.rawValue) } icon: { s.tile(20) }.tag(s)
                }
            }
            .listStyle(.sidebar)

            if model.loaded && !model.firmware.isEmpty {
                Text("Firmware \(model.firmware)").font(.caption2).foregroundStyle(.tertiary).padding(.bottom, 10)
            }
        }
    }

    private var status: String {
        guard model.connected else { return "Not connected" }
        guard model.supported else { return "Not supported yet" }
        guard model.loaded else { return "Connecting…" }
        var parts = ["\(String(model.liveDPI)) DPI"]
        if let b = model.extras.battery { parts.append("\(b)%" + (model.extras.charging == true ? " charging" : "")) }
        return "Connected · " + parts.joined(separator: " · ")
    }
}

/// The detailed drawing for the Viper Mini; a simpler lit mouse for other models.
struct DeviceImage: View {
    var info: MouseInfo?
    var lighting: Lighting
    var brightness: Int
    var highlight: MouseButton? = nil
    var animate = true

    var body: some View {
        if info?.isViperMini ?? true {
            MouseView(lighting: lighting, brightness: brightness, highlight: highlight, animate: animate)
        } else {
            GenericMouseView(lighting: info?.zoneList.isEmpty == false ? lighting : Lighting(effect: .off), brightness: brightness, highlight: highlight)
        }
    }
}

/// The profile picker in the toolbar.
struct ProfileMenu: View {
    @EnvironmentObject var model: Model
    var manage: () -> Void
    @ViewState private var naming = false
    @ViewState private var name = ""

    var body: some View {
        Menu {
            ForEach(model.profiles) { p in
                Button { model.apply(p.config) } label: {
                    if p.id == model.currentProfile?.id { Label(p.name, systemImage: "checkmark") } else { Text(p.name) }
                }
            }
            if !model.profiles.isEmpty { Divider() }
            Button("Save as Profile…") { name = ""; naming = true }
            Button("Manage Profiles…", action: manage)
        } label: {
            Label(model.currentProfile?.name ?? "Unsaved settings", systemImage: "square.stack")
                .labelStyle(.titleAndIcon)
        }
        .help("Profile")
        .accessibilityLabel("Profile")
        .alert("Save as profile", isPresented: $naming) {
            TextField("Name", text: $name)
            Button("Save") { model.saveProfile(named: name) }
            Button("Cancel", role: .cancel) {}
        } message: { Text("Saves DPI, polling rate, lighting and buttons for this mouse. Using an existing name replaces that profile.") }
    }
}

struct ProfilesSection: View {
    @EnvironmentObject var model: Model
    @ViewState private var naming = false
    @ViewState private var name = ""
    @ViewState private var renaming: Profile?
    @ViewState private var newName = ""
    @ViewState private var deleting: Profile?
    @ViewState private var resetting = false

    var body: some View {
        SwiftUI.Section("Saved profiles") {
            if model.profiles.isEmpty {
                Text("No profiles yet. Save your current settings to switch back to them in one click.")
                    .foregroundStyle(.secondary)
            }
            ForEach(model.profiles) { p in
                let current = p.id == model.currentProfile?.id
                HStack(spacing: 12) {
                    DeviceImage(info: model.info, lighting: p.config.lighting, brightness: p.config.brightness, animate: false)
                        .frame(width: 22, height: 40)
                    VStack(alignment: .leading, spacing: 2) {
                        Text(p.name).fontWeight(current ? .semibold : .regular)
                        Text(p.summary).font(.caption).foregroundStyle(.secondary).lineLimit(1)
                    }
                    Spacer()
                    if current {
                        Label("In use", systemImage: "checkmark.circle.fill").foregroundStyle(.green).labelStyle(.titleAndIcon).font(.callout)
                    } else {
                        Button("Use") { model.apply(p.config) }
                    }
                    Menu {
                        Button("Rename…") { newName = p.name; renaming = p }
                        Button("Update with Current Settings") { model.update(p) }
                        Button("Duplicate") { model.duplicate(p) }
                        Button("Export…") { export(p) }
                        Divider()
                        Button("Delete…", role: .destructive) { deleting = p }
                    } label: { Image(systemName: "ellipsis.circle") }
                        .menuStyle(.borderlessButton).menuIndicator(.hidden).fixedSize()
                        .accessibilityLabel("More for \(p.name)")
                }
                .contextMenu {
                    Button("Rename…") { newName = p.name; renaming = p }
                    Button("Duplicate") { model.duplicate(p) }
                    Button("Export…") { export(p) }
                    Divider()
                    Button("Delete…", role: .destructive) { deleting = p }
                }
            }
        }
        SwiftUI.Section {
            HStack {
                Button("Save Current Settings…") { name = ""; naming = true }
                Button("Import…", action: importProfile)
                Spacer()
                Button("Reset Mouse to Defaults…", role: .destructive) { resetting = true }
            }
        } footer: {
            Text("Profiles are kept on this Mac. Exported profiles are small files you can share or back up.")
                .font(.footnote).foregroundStyle(.secondary).frame(maxWidth: .infinity, alignment: .leading)
        }
        .alert("Save as profile", isPresented: $naming) {
            TextField("Name", text: $name)
            Button("Save") { model.saveProfile(named: name) }
            Button("Cancel", role: .cancel) {}
        } message: { Text("Using an existing name replaces that profile.") }
        .alert("Rename profile", isPresented: Binding(get: { renaming != nil }, set: { if !$0 { renaming = nil } }), presenting: renaming) { p in
            TextField("Name", text: $newName)
            Button("Rename") { model.rename(p, to: newName) }
            Button("Cancel", role: .cancel) {}
        }
        .alert("Delete “\(deleting?.name ?? "")”?", isPresented: Binding(get: { deleting != nil }, set: { if !$0 { deleting = nil } }),
               presenting: deleting) { p in
            Button("Delete", role: .destructive) { model.delete(p) }
            Button("Cancel", role: .cancel) {}
        } message: { _ in Text("The settings on the mouse stay as they are.") }
        .alert("Reset the mouse to defaults?", isPresented: $resetting) {
            Button("Reset", role: .destructive) { model.apply(Config()) }
            Button("Cancel", role: .cancel) {}
        } message: { Text("This replaces the DPI, polling rate, lighting and button settings on the mouse with the app's defaults. Saved profiles are kept.") }
    }

    private func export(_ p: Profile) {
        let panel = NSSavePanel()
        panel.nameFieldStringValue = p.name + ".mouseprofile"
        panel.allowedContentTypes = [.json]
        panel.allowsOtherFileTypes = true
        guard panel.runModal() == .OK, let url = panel.url else { return }
        model.export(p, to: url)
    }

    private func importProfile() {
        let panel = NSOpenPanel()
        panel.allowedContentTypes = [.json, .data]
        panel.allowsMultipleSelection = true
        guard panel.runModal() == .OK else { return }
        for url in panel.urls { model.importProfile(from: url) }
    }
}

struct SettingsView: View {
    @AppStorage(Pref.menuBar) private var menuBar = true
    @AppStorage(Pref.dpiHUD) private var hud = true
    @ViewState private var login = SMAppService.mainApp.status == .enabled
    @ViewState private var loginError: String?
    @AppStorage(HIDWatcher.pref) private var glowRemapped = false
    @ViewState private var allowed = HIDWatcher.allowed

    var body: some View {
        Form {
            SwiftUI.Section {
                Toggle("Show in menu bar", isOn: $menuBar)
                Toggle("Show the DPI on screen when you press the DPI button", isOn: $hud)
                Toggle("Open at login", isOn: Binding(get: { login }, set: { on in
                    do { if on { try SMAppService.mainApp.register() } else { try SMAppService.mainApp.unregister() }; loginError = nil }
                    catch { loginError = error.localizedDescription }
                    login = SMAppService.mainApp.status == .enabled
                }))
                Toggle("Light up remapped buttons too", isOn: Binding(get: { glowRemapped }, set: { on in
                    glowRemapped = on
                    if on && !HIDWatcher.allowed { HIDWatcher.ask() }
                    allowed = HIDWatcher.allowed
                }))
                if glowRemapped && !allowed {
                    LabeledContent("RazerMac needs Input Monitoring") {
                        Button("Open Privacy Settings") {
                            NSWorkspace.shared.open(URL(string: "x-apple.systempreferences:com.apple.preference.security?Privacy_ListenEvent")!)
                        }
                    }
                    .onReceive(Timer.publish(every: 1, on: .main, in: .common).autoconnect()) { _ in allowed = HIDWatcher.allowed }
                }
            } footer: {
                Text(loginError ?? "With the menu bar icon on, closing the window keeps RazerMac running there, so the DPI indicator keeps working.\n\nLighting up remapped buttons reads the mouse's own button and key signals, so the Mac asks for Input Monitoring. Only this mouse is read, and nothing is saved or sent anywhere.")
                    .font(.footnote).foregroundStyle(loginError == nil ? Color.secondary : Color.red).multilineTextAlignment(.leading)
                    .frame(maxWidth: .infinity, alignment: .leading)
            }
        }
        .formStyle(.grouped)
        .frame(width: 460)
        .fixedSize(horizontal: false, vertical: true)
    }
}

/// The menu under the menu bar icon: quick switches without opening the window.
struct MenuBarMenu: View {
    @EnvironmentObject var model: Model
    @Environment(\.openWindow) private var openWindow

    var body: some View {
        if model.connected && model.loaded {
            Text("\(model.info?.shortName ?? model.deviceName) · \(String(model.liveDPI)) DPI")
            Divider()
            SwiftUI.Section("DPI") {
                ForEach(model.config.stages.dpi.indices, id: \.self) { i in
                    Toggle("\(String(model.config.stages.dpi[i])) DPI", isOn: Binding(get: { model.config.stages.active == i }, set: { _ in
                        var s = model.config.stages
                        s.active = i
                        model.setStages(s)
                    }))
                }
            }
            if let rates = model.info?.pollRates, !rates.isEmpty {
                Picker("Polling Rate", selection: Binding(get: { model.config.poll }, set: model.setPoll)) {
                    ForEach(rates, id: \.self) { Text("\(String($0)) Hz").tag($0) }
                }
            }
            if !model.profiles.isEmpty {
                Picker("Profile", selection: Binding(get: { model.currentProfile?.id }, set: { id in
                    if let p = model.profiles.first(where: { $0.id == id }) { model.apply(p.config) }
                })) {
                    ForEach(model.profiles) { Text($0.name).tag(Optional($0.id)) }
                }
            }
        } else {
            Text(model.connected ? "\(model.deviceName) · \(model.supported ? "connecting…" : "not supported")" : "No Razer mouse connected")
        }
        Divider()
        Button("Open RazerMac…") { openWindow(id: "main"); NSApp.activate() }.keyboardShortcut("o")
        SettingsLink { Text("Settings…") }.keyboardShortcut(",")
        Divider()
        Button("Quit RazerMac") { NSApp.terminate(nil) }.keyboardShortcut("q")
    }
}

extension Profile {
    var summary: String {
        let dpi = config.stages.dpi.map { String($0) }.joined(separator: " / ")
        return "\(dpi) DPI · \(String(config.poll)) Hz" + (MouseInfo.find(UInt16(model))?.zoneList.isEmpty == false ? " · \(config.lighting.effect.rawValue)" : "")
    }
}
