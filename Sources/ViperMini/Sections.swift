import SwiftUI


struct PerformanceSections: View {
    @EnvironmentObject var model: Model
    var body: some View {
        let info = model.info
        if info?.dpi ?? true {
            Section {
                if let steps = info?.dpiSteps {
                    Picker("DPI", selection: Binding(get: { model.config.stages.dpi.first ?? steps[0] },
                                                     set: { model.setStages(Stages(dpi: [$0], active: 0)) })) {
                        ForEach(steps, id: \.self) { Text(String($0)).tag($0) }
                    }
                    .pickerStyle(.segmented)
                } else {
                    ForEach(model.config.stages.dpi.indices, id: \.self) { StageRow(index: $0) }
                }
                if info?.stages ?? true, model.config.stages.dpi.count < 5 {
                    Button("Add stage", systemImage: "plus") {
                        var s = model.config.stages
                        s.dpi.append(min((s.dpi.last ?? 800) + 400, info?.dpiRange.upperBound ?? 8500))
                        model.setStages(s)
                    }
                }
            } header: { Text(info?.stages ?? true ? "DPI stages" : "DPI") } footer: {
                Text(info?.stages ?? true ? "The DPI button on the mouse steps through these. Up to \(String(info?.dpiRange.upperBound ?? 8500)) DPI."
                     : info?.dpiSteps != nil ? "This mouse has four fixed DPI settings." : "Up to \(String(info?.dpiRange.upperBound ?? 8500)) DPI.")
                    .font(.footnote).foregroundStyle(.secondary).frame(maxWidth: .infinity, alignment: .leading)
            }
        }
        if let i = info, i.hasScroll { ScrollWheelSection() }
        Section {
            if let rates = info?.pollRates, !rates.isEmpty {
                Picker("Polling rate", selection: Binding(get: { model.config.poll }, set: model.setPoll)) {
                    ForEach(rates, id: \.self) { Text(rates.count > 4 && $0 >= 1000 ? "\($0 / 1000)K" : "\(String($0)) Hz").tag($0) }
                }.pickerStyle(.segmented)
            }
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
        let range = model.info?.dpiRange ?? 100...8500
        s.dpi[index] = min(max(v, range.lowerBound), range.upperBound)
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
                   in: log2(100)...log2(Double(model.info?.dpiRange.upperBound ?? 8500)))
                .labelsHidden()
                .accessibilityLabel("Stage \(index + 1) DPI").accessibilityValue("\(value)")
            TextField("DPI", text: $text)
                .labelsHidden().textFieldStyle(.roundedBorder).multilineTextAlignment(.trailing)
                .monospacedDigit().frame(width: 64).focused($editing).onSubmit(commit)
            if model.info?.stages ?? true { Button {
                var s = model.config.stages
                s.dpi.remove(at: index)
                if s.active > index || s.active >= s.dpi.count { s.active -= 1 }
                model.setStages(s)
            } label: { Image(systemName: "minus.circle") }
                .buttonStyle(.plain).foregroundStyle(.secondary)
                .disabled(model.config.stages.dpi.count == 1)
                .accessibilityLabel("Remove stage \(index + 1)") }
        }
        .onAppear { text = String(value) }
        .onChange(of: value) { _, v in if !editing { text = String(v) } }
        .onChange(of: editing) { _, now in if !now { commit() } }
    }
}

struct LightingSection: View {
    @EnvironmentObject var model: Model
    var body: some View {
        let zones = model.info?.zoneList ?? []
        ForEach(zones) { z in ZoneSection(zone: z, titled: zones.count > 1) }
    }
}

/// Effect, colors and brightness for one lit area.
struct ZoneSection: View {
    @EnvironmentObject var model: Model
    let zone: Zone
    let titled: Bool

    private var lighting: Lighting { model.lighting(zone) }

    private func bind<T>(_ key: WritableKeyPath<Lighting, T>) -> Binding<T> {
        Binding(get: { lighting[keyPath: key] }, set: { v in
            var l = lighting
            l[keyPath: key] = v
            model.setLighting(l, zone: zone)
        })
    }

    private func color(_ key: WritableKeyPath<Lighting, RGB>) -> Binding<Color> {
        Binding(get: { lighting[keyPath: key].swiftUI }, set: { new in
            guard let c = NSColor(new).usingColorSpace(.sRGB) else { return }
            func byte(_ v: CGFloat) -> UInt8 { UInt8((min(max(v, 0), 1) * 255).rounded()) }
            let rgb = RGB(r: byte(c.redComponent), g: byte(c.greenComponent), b: byte(c.blueComponent))
            if rgb != lighting[keyPath: key] { bind(key).wrappedValue = rgb }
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
                    let on = lighting[keyPath: key] == rgb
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
        let effect = lighting.effect
        let effects = model.info?.effects(zone) ?? []
        Section {
            if !effects.isEmpty {
                Picker("Effect", selection: bind(\.effect)) { ForEach(effects) { Text($0.rawValue).tag($0) } }
            }
            if effect.usesColor && effects.contains(effect) { colorRow("Color", \.color) }
            if effect == .breathingDual { colorRow("Second color", \.color2) }
            if effect == .reactive {
                Picker("Glow after a click", selection: bind(\.speed)) {
                    Text("Shortest").tag(1); Text("Short").tag(2); Text("Long").tag(3); Text("Longest").tag(4)
                }
            }
            if effect == .wave {
                Picker("Direction", selection: bind(\.direction)) { Text("Forward").tag(1); Text("Backward").tag(2) }
                    .pickerStyle(.segmented)
            }
            if effect != .off, model.info?.hasBrightness(zone) ?? false {
                LabeledContent("Brightness") {
                    HStack {
                        Slider(value: Binding(get: { Double(model.brightness(zone)) }, set: { model.setBrightness(Int($0.rounded()), zone: zone) }), in: 0...255)
                            .labelsHidden().accessibilityLabel("\(zone.name) brightness")
                        Text("\(Int((Double(model.brightness(zone)) / 255 * 100).rounded()))%")
                            .monospacedDigit().frame(width: 44, alignment: .trailing)
                    }
                }
            }
        } header: {
            if titled { Text(zone.name) }
        }
    }
}

struct ScrollWheelSection: View {
    @EnvironmentObject var model: Model
    var body: some View {
        let e = model.extras
        Section("Scroll wheel") {
            if let v = e.freeSpin {
                Toggle("Free spin", isOn: Binding(get: { v }, set: model.setFreeSpin))
            }
            if let v = e.scrollAcceleration {
                Toggle("Scroll acceleration", isOn: Binding(get: { v }, set: model.setScrollAcceleration))
            }
            if let v = e.smartReel {
                Toggle("Switch to free spin when you scroll fast", isOn: Binding(get: { v }, set: model.setSmartReel))
            }
        }
    }
}

struct PowerSection: View {
    @EnvironmentObject var model: Model
    var body: some View {
        let e = model.extras
        if let b = e.battery {
            Section("Battery") {
                LabeledContent("Charge") {
                    HStack(spacing: 8) {
                        Image(systemName: e.charging == true ? "battery.100percent.bolt" : b > 60 ? "battery.75percent" : b > 20 ? "battery.25percent" : "battery.0percent")
                            .foregroundStyle(b <= 20 && e.charging != true ? Color.red : Color.secondary)
                        Text("\(b)%" + (e.charging == true ? ", charging" : "")).monospacedDigit()
                    }
                }
            }
        }
        if e.idleMinutes != nil || e.lowBattery != nil {
            Section {
                if let m = e.idleMinutes {
                    Picker("Sleep after", selection: Binding(get: { m }, set: { model.setIdle(minutes: $0) })) {
                        ForEach(Array(Set([1, 2, 3, 5, 10, 15, m])).sorted(), id: \.self) { Text("\($0) min").tag($0) }
                    }
                }
                if let l = e.lowBattery {
                    Picker("Low battery warning at", selection: Binding(get: { l }, set: { model.setLowBattery(percent: $0) })) {
                        ForEach(Array(Set([5, 10, 15, 20, 25, l])).sorted(), id: \.self) { Text("\($0)%").tag($0) }
                    }
                }
            } footer: {
                Text("Sleep saves battery when the mouse isn't moving.")
                    .font(.footnote).foregroundStyle(.secondary).frame(maxWidth: .infinity, alignment: .leading)
            }
        }
        if e == Extras() {
            Section { Text("This mouse didn't report any battery or sleep settings.").foregroundStyle(.secondary) }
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
            Text("After you change left click, RazerMac asks whether to keep it, and changes it back after \(Int(Model.leftCheckSeconds)) seconds if you don't answer. Press Return to keep it.")
                .font(.footnote).foregroundStyle(.secondary).multilineTextAlignment(.leading).frame(maxWidth: .infinity, alignment: .leading)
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

/// Asks to keep a new left click, counting down to changing it back. Works from the keyboard alone.
struct LeftCheckSheet: View {
    @EnvironmentObject var model: Model

    var body: some View {
        VStack(spacing: 14) {
            Image(systemName: "computermouse").font(.system(size: 34)).foregroundStyle(.tint)
            Text("Keep the new left click?").font(.headline)
            let now = model.config.actions[.left] ?? MouseButton.left.factory
            Text("Left click now does: \(now.name).").foregroundStyle(.secondary)
            TimelineView(.periodic(from: .now, by: 1)) { ctx in
                let left = max(0, Int((model.leftCheck?.deadline.timeIntervalSince(ctx.date) ?? 0).rounded(.up)))
                Text("Changing back in \(left) second\(left == 1 ? "" : "s").").monospacedDigit().foregroundStyle(.secondary)
            }
            HStack {
                Button("Change Back") { model.revertLeft() }.keyboardShortcut(.cancelAction)
                Button("Keep") { model.keepLeft() }.keyboardShortcut(.defaultAction)
            }
            Text("Return keeps it, Esc changes it back.").font(.caption).foregroundStyle(.tertiary)
        }
        .padding(24).frame(width: 340)
        .interactiveDismissDisabled()
    }
}
