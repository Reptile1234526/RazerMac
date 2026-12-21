import SwiftUI

extension RGB {
    var swiftUI: Color { Color(.sRGB, red: Double(r) / 255, green: Double(g) / 255, blue: Double(b) / 255) }
}

/// Outline of the mouse seen from above, in a 100 x 170 box.
private struct BodyShape: Shape {
    func path(in r: CGRect) -> Path {
        func p(_ x: Double, _ y: Double) -> CGPoint { CGPoint(x: r.minX + x / 100 * r.width, y: r.minY + y / 170 * r.height) }
        var s = Path()
        s.move(to: p(50, 1))
        s.addCurve(to: p(90, 9), control1: p(66, 0), control2: p(84, 2))
        s.addCurve(to: p(94, 62), control1: p(96, 20), control2: p(95, 44))
        s.addCurve(to: p(50, 169), control1: p(96, 112), control2: p(93, 170))
        s.addCurve(to: p(6, 62), control1: p(7, 170), control2: p(4, 112))
        s.addCurve(to: p(10, 9), control1: p(5, 44), control2: p(4, 20))
        s.addCurve(to: p(50, 1), control1: p(16, 2), control2: p(34, 0))
        return s
    }
}

/// The right main button: right of the wheel groove, down to the angled seam.
private struct RightButton: Shape {
    func path(in r: CGRect) -> Path {
        func p(_ x: Double, _ y: Double) -> CGPoint { CGPoint(x: r.minX + x / 100 * r.width, y: r.minY + y / 170 * r.height) }
        var s = Path()
        s.move(to: p(57, 0)); s.addLine(to: p(100, 0)); s.addLine(to: p(100, 104)); s.addLine(to: p(58, 78)); s.addLine(to: p(57, 78))
        s.closeSubpath()
        return s
    }
}

/// The left main button, the mirror image of the right one.
private struct LeftButton: Shape {
    func path(in r: CGRect) -> Path {
        func p(_ x: Double, _ y: Double) -> CGPoint { CGPoint(x: r.minX + x / 100 * r.width, y: r.minY + y / 170 * r.height) }
        var s = Path()
        s.move(to: p(43, 0)); s.addLine(to: p(0, 0)); s.addLine(to: p(0, 104)); s.addLine(to: p(42, 78)); s.addLine(to: p(43, 78))
        s.closeSubpath()
        return s
    }
}

/// A drawing of the mouse that shows its light and points out one button.
struct MouseView: View {
    var lighting: Lighting
    var brightness: Int
    var highlight: MouseButton?
    var animate = true
    @Environment(\.accessibilityReduceMotion) private var reduceMotion

    private var moves: Bool {
        animate && !reduceMotion && [.breathing, .breathingDual, .breathingRandom, .spectrum, .wave].contains(lighting.effect)
    }

    private func light(at t: Double) -> (Color, Double) {
        let pulse = moves ? (1 - cos(t * 2 * .pi / 3)) / 2 : 1
        let cycle = Int(t / 3)
        switch lighting.effect {
        case .off: return (.clear, 0)
        case .solid, .reactive, .on: return (lighting.color.swiftUI, 1)
        case .breathing: return (lighting.color.swiftUI, pulse)
        case .breathingDual: return ((cycle % 2 == 0 ? lighting.color : lighting.color2).swiftUI, pulse)
        case .breathingRandom: return (Color(hue: Double(cycle * 37 % 100) / 100, saturation: 1, brightness: 1), pulse)
        case .spectrum, .wave: return (Color(hue: moves ? (t / 8).truncatingRemainder(dividingBy: 1) : 0.38, saturation: 1, brightness: 1), 1)
        }
    }

    var body: some View {
        TimelineView(.animation(minimumInterval: 1 / 20, paused: !moves)) { context in
            let (color, level) = light(at: context.date.timeIntervalSinceReferenceDate.truncatingRemainder(dividingBy: 86400))
            GeometryReader { g in
                drawing(color: color, level: level * Double(brightness) / 255, u: g.size.width / 100)
            }
        }
        .aspectRatio(100 / 184, contentMode: .fit)
        .animation(.easeOut(duration: 0.12), value: highlight)
        .accessibilityHidden(true)
    }

    private var accent: Color { .accentColor }
    private func lit(_ b: MouseButton) -> Bool { highlight == b }

    /// A raised plastic part: shaded from the light at the top, or the accent color when pointed out.
    private func part(_ b: MouseButton) -> AnyShapeStyle {
        lit(b) ? AnyShapeStyle(accent.gradient)
            : AnyShapeStyle(LinearGradient(colors: [Color(white: 0.32), Color(white: 0.15)], startPoint: .top, endPoint: .bottom))
    }

    private func drawing(color: Color, level: Double, u: Double) -> some View {
        let shell = BodyShape()
        let glow = color.opacity(level)
        return VStack(spacing: 0) {
            cable(u).frame(width: 100 * u, height: 14 * u)
            ZStack {
            // Underglow on the desk: the light strip runs around the rear edge
            Ellipse()
                .fill(RadialGradient(colors: [color.opacity(0.65 * level), color.opacity(0.22 * level), .clear], center: .center,
                                     startRadius: 10 * u, endRadius: 62 * u))
                .frame(width: 160 * u, height: 92 * u).position(x: 50 * u, y: 158 * u)
            // Contact shadow
            shell.fill(Color.black.opacity(0.6)).offset(y: 3 * u).blur(radius: 4 * u)
            // The light strip itself, glowing out from under the rear half
            shell.stroke(glow.opacity(0.9), lineWidth: 3.4 * u).blur(radius: 3.2 * u)
                .mask(LinearGradient(stops: [.init(color: .clear, location: 0.66), .init(color: .white, location: 0.86)], startPoint: .top, endPoint: .bottom))
            // Side buttons, on the left edge
            sideButton(.forward, y: 68, u)
            sideButton(.back, y: 94, u)
            // Shell: matte black, rounded
            shell.fill(LinearGradient(colors: [Color(white: 0.2), Color(white: 0.12), Color(white: 0.07)], startPoint: .top, endPoint: .bottom))
            shell.fill(RadialGradient(colors: [Color.white.opacity(0.11), .clear], center: UnitPoint(x: 0.42, y: 0.6), startRadius: 0, endRadius: 62 * u))
            shell.fill(LinearGradient(stops: [.init(color: .black.opacity(0.5), location: 0), .init(color: .clear, location: 0.24),
                                              .init(color: .clear, location: 0.76), .init(color: .black.opacity(0.55), location: 1)],
                                      startPoint: .leading, endPoint: .trailing))
            // The two main buttons catch a little more light
            shell.fill(LinearGradient(colors: [Color.white.opacity(0.07), .clear], startPoint: .top, endPoint: UnitPoint(x: 0.5, y: 0.55)))
            if lit(.left) {
                LeftButton().fill(accent.opacity(0.5)).frame(width: 100 * u, height: 170 * u).mask(shell)
            }
            if lit(.right) {
                RightButton().fill(accent.opacity(0.5)).frame(width: 100 * u, height: 170 * u).mask(shell)
            }
            // Rim light along the edge
            shell.stroke(LinearGradient(colors: [Color.white.opacity(0.4), Color.white.opacity(0.07), Color.white.opacity(0.16)], startPoint: .top, endPoint: .bottom),
                         lineWidth: 0.7 * u)
            // Seams: down the middle, and where the buttons end
            chevron(u)
            // Scroll wheel in its slot
            RoundedRectangle(cornerRadius: 5 * u, style: .continuous).fill(Color(white: 0.055))
                .overlay(RoundedRectangle(cornerRadius: 5 * u, style: .continuous).stroke(Color.white.opacity(0.08), lineWidth: 0.6 * u))
                .frame(width: 12.5 * u, height: 76 * u).position(x: 50 * u, y: 34 * u).mask(shell)
            wheel(u).frame(width: 9 * u, height: 32 * u).position(x: 50 * u, y: 30 * u)
                .shadow(color: lit(.middle) ? accent : .clear, radius: 4 * u)
            // DPI button behind the wheel
            RoundedRectangle(cornerRadius: 2.2 * u, style: .continuous).fill(part(.dpi))
                .overlay(RoundedRectangle(cornerRadius: 2.2 * u, style: .continuous).stroke(Color.black.opacity(0.8), lineWidth: 0.7 * u))
                .frame(width: 9 * u, height: 9 * u).position(x: 50 * u, y: 62 * u)
                .shadow(color: lit(.dpi) ? accent : .clear, radius: 4 * u)
            // A plain engraved mark on the palm (not Razer's logo)
            Circle().stroke(Color(white: 0.2), lineWidth: 1.6 * u).frame(width: 15 * u, height: 15 * u).position(x: 50 * u, y: 140 * u)
            Circle().stroke(glow, lineWidth: 1.6 * u).frame(width: 15 * u, height: 15 * u).position(x: 50 * u, y: 140 * u)
                .shadow(color: glow, radius: 3 * u)
            }.frame(width: 100 * u, height: 170 * u)
        }
    }

    /// Braided cable leaving the front, fading out upward.
    private func cable(_ u: Double) -> some View {
        ZStack {
            Capsule().fill(LinearGradient(colors: [Color(white: 0.16), Color(white: 0.3), Color(white: 0.16)], startPoint: .leading, endPoint: .trailing))
                .frame(width: 4 * u)
            VStack(spacing: 1.1 * u) { ForEach(0..<10, id: \.self) { _ in Capsule().fill(Color.black.opacity(0.45)).frame(width: 3.6 * u, height: 0.5 * u) } }
        }
        .mask(LinearGradient(stops: [.init(color: .clear, location: 0), .init(color: .white, location: 0.6)], startPoint: .top, endPoint: .bottom))
        .offset(y: 1 * u)
    }

    /// The Viper's angled seam where the two main buttons end, with the raised palm edge below it.
    private func chevron(_ u: Double) -> some View {
        func pt(_ x: Double, _ y: Double) -> CGPoint { CGPoint(x: x * u, y: y * u) }
        let line = Path { p in
            p.move(to: pt(0, 104)); p.addLine(to: pt(42, 78)); p.addLine(to: pt(58, 78)); p.addLine(to: pt(100, 104))
        }
        let ridge = Path { p in
            p.move(to: pt(0, 112)); p.addLine(to: pt(41, 85)); p.addLine(to: pt(59, 85)); p.addLine(to: pt(100, 112))
        }
        return ZStack {
            line.stroke(Color.white.opacity(0.1), lineWidth: 0.6 * u).offset(y: 0.6 * u)
            line.stroke(Color.black, lineWidth: 1.2 * u)
            ridge.stroke(Color.white.opacity(0.07), lineWidth: 0.8 * u)
        }.mask(BodyShape())
    }

    private func sideButton(_ b: MouseButton, y: Double, _ u: Double) -> some View {
        Capsule().fill(part(b))
            .overlay(Capsule().stroke(Color.black.opacity(0.85), lineWidth: 0.7 * u))
            .frame(width: 7 * u, height: 24 * u).position(x: 5.5 * u, y: y * u)
            .shadow(color: lit(b) ? accent : .clear, radius: 4 * u)
    }

    private func seam(from a: (Double, Double), to b: (Double, Double), _ u: Double, curve: Double = 0) -> some View {
        let path = Path { p in
            p.move(to: CGPoint(x: a.0 * u, y: a.1 * u))
            p.addQuadCurve(to: CGPoint(x: b.0 * u, y: b.1 * u), control: CGPoint(x: (a.0 + b.0) / 2 * u, y: ((a.1 + b.1) / 2 + curve) * u))
        }
        return ZStack {
            path.stroke(Color.white.opacity(0.09), lineWidth: 0.6 * u).offset(x: 0.5 * u, y: 0.5 * u)
            path.stroke(Color.black, lineWidth: 1.1 * u)
        }.mask(BodyShape())
    }

    /// Rubber wheel with grip ridges, shaded like a cylinder.
    private func wheel(_ u: Double) -> some View {
        let shape = RoundedRectangle(cornerRadius: 3.5 * u, style: .continuous)
        return ZStack {
            shape.fill(lit(.middle) ? AnyShapeStyle(accent.gradient)
                       : AnyShapeStyle(LinearGradient(colors: [Color(white: 0.1), Color(white: 0.38), Color(white: 0.1)], startPoint: .leading, endPoint: .trailing)))
            GeometryReader { g in
                Path { p in
                    var y = 1.2 * u
                    while y < g.size.height { p.move(to: CGPoint(x: 0, y: y)); p.addLine(to: CGPoint(x: g.size.width, y: y)); y += 1.9 * u }
                }.stroke(Color.black.opacity(0.55), lineWidth: 0.55 * u)
            }.mask(shape)
            shape.fill(LinearGradient(colors: [Color.black.opacity(0.55), .clear, .clear, Color.black.opacity(0.55)], startPoint: .top, endPoint: .bottom))
        }
    }
}

struct IconView: View {
    var body: some View {
        ZStack {
            RoundedRectangle(cornerRadius: 185, style: .continuous)
                .fill(LinearGradient(colors: [Color(white: 0.24), Color(white: 0.07)], startPoint: .top, endPoint: .bottom))
                .frame(width: 824, height: 824)
            MouseView(lighting: Lighting(effect: .solid, color: RGB(r: 60, g: 255, b: 120)), brightness: 255, animate: false)
                .frame(height: 640)
                .frame(width: 824, height: 824)
                .clipShape(RoundedRectangle(cornerRadius: 185, style: .continuous))
        }.frame(width: 1024, height: 1024)
    }
}

/// A plain lit mouse, for models without their own drawing.
struct GenericMouseView: View {
    var lighting: Lighting
    var brightness: Int
    var highlight: MouseButton? = nil

    var body: some View {
        let level = lighting.effect == .off ? 0 : Double(brightness) / 255
        let color: Color = lighting.effect == .spectrum || lighting.effect == .wave || lighting.effect == .breathingRandom
            ? Color(hue: 0.38, saturation: 1, brightness: 1) : lighting.color.swiftUI
        GeometryReader { g in
            let u = g.size.width / 100
            ZStack {
                Ellipse()
                    .fill(RadialGradient(colors: [color.opacity(0.55 * level), .clear], center: .center, startRadius: 8 * u, endRadius: 60 * u))
                    .frame(width: 150 * u, height: 100 * u).position(x: 50 * u, y: 150 * u)
                BodyShape().fill(Color.black.opacity(0.6)).offset(y: 3 * u).blur(radius: 4 * u)
                BodyShape().fill(LinearGradient(colors: [Color(white: 0.22), Color(white: 0.08)], startPoint: .top, endPoint: .bottom))
                BodyShape().fill(RadialGradient(colors: [Color.white.opacity(0.1), .clear], center: UnitPoint(x: 0.42, y: 0.6), startRadius: 0, endRadius: 62 * u))
                BodyShape().stroke(Color.white.opacity(0.18), lineWidth: 0.7 * u)
                Path { p in p.move(to: CGPoint(x: 50 * u, y: 1 * u)); p.addLine(to: CGPoint(x: 50 * u, y: 72 * u)) }
                    .stroke(Color.black, lineWidth: 1.1 * u)
                Path { p in p.move(to: CGPoint(x: 6 * u, y: 72 * u)); p.addQuadCurve(to: CGPoint(x: 94 * u, y: 72 * u), control: CGPoint(x: 50 * u, y: 80 * u)) }
                    .stroke(Color.black, lineWidth: 1.1 * u).mask(BodyShape())
                // Pressed buttons light up, as on the detailed Viper Mini drawing.
                // Each main button runs down to its half of the curved seam (the seam's curve split at the middle).
                ForEach([MouseButton.left, .right], id: \.self) { side in
                    if highlight == side {
                        let m: (CGFloat) -> CGFloat = { side == .left ? $0 * u : (100 - $0) * u }
                        Path { p in
                            p.move(to: CGPoint(x: m(-2), y: -2 * u)); p.addLine(to: CGPoint(x: m(50), y: -2 * u))
                            p.addLine(to: CGPoint(x: m(50), y: 76 * u))
                            p.addQuadCurve(to: CGPoint(x: m(6), y: 72 * u), control: CGPoint(x: m(28), y: 76 * u))
                            p.addLine(to: CGPoint(x: m(-2), y: 72 * u)); p.closeSubpath()
                        }
                        .fill(Color.accentColor.opacity(0.5)).mask(BodyShape())
                    }
                }
                RoundedRectangle(cornerRadius: 4 * u).fill(highlight == .middle ? AnyShapeStyle(Color.accentColor.gradient) : AnyShapeStyle(Color(white: 0.3)))
                    .frame(width: 8 * u, height: 24 * u).position(x: 50 * u, y: 28 * u)
                    .shadow(color: highlight == .middle ? .accentColor : .clear, radius: 4 * u)
                // Side buttons: shown only while pressed, since their place differs from mouse to mouse.
                ForEach([MouseButton.forward, .back], id: \.self) { b in
                    if highlight == b {
                        Capsule().fill(Color.accentColor.gradient).frame(width: 4 * u, height: 14 * u)
                            .position(x: 5 * u, y: (b == .forward ? 62 : 79) * u).shadow(color: .accentColor, radius: 4 * u)
                    }
                }
                Circle().stroke(color.opacity(level), lineWidth: 1.6 * u).frame(width: 15 * u, height: 15 * u)
                    .position(x: 50 * u, y: 135 * u).shadow(color: color.opacity(level), radius: 3 * u)
            }
            .frame(width: 100 * u, height: 170 * u)
        }
        .aspectRatio(100 / 170, contentMode: .fit)
        .animation(.easeOut(duration: 0.12), value: highlight)
        .accessibilityHidden(true)
    }
}
