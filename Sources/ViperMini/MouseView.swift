import SwiftUI

extension RGB {
    var swiftUI: Color { Color(.sRGB, red: Double(r) / 255, green: Double(g) / 255, blue: Double(b) / 255) }
}

/// Outline of the mouse seen from above, in a 100 x 190 box.
private struct BodyShape: Shape {
    func path(in r: CGRect) -> Path {
        func p(_ x: Double, _ y: Double) -> CGPoint { CGPoint(x: r.minX + x / 100 * r.width, y: r.minY + y / 190 * r.height) }
        var s = Path()
        s.move(to: p(50, 1))
        s.addCurve(to: p(91, 14), control1: p(68, 1), control2: p(88, 2))
        s.addCurve(to: p(88, 88), control1: p(96, 40), control2: p(87, 62))
        s.addCurve(to: p(50, 189), control1: p(93, 130), control2: p(96, 189))
        s.addCurve(to: p(12, 88), control1: p(4, 189), control2: p(7, 130))
        s.addCurve(to: p(9, 14), control1: p(13, 62), control2: p(4, 40))
        s.addCurve(to: p(50, 1), control1: p(12, 2), control2: p(32, 1))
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
        animate && !reduceMotion && [.breathing, .breathingDual, .breathingRandom, .spectrum].contains(lighting.effect)
    }

    private func light(at t: Double) -> (Color, Double) {
        let pulse = moves ? (1 - cos(t * 2 * .pi / 3)) / 2 : 1
        let cycle = Int(t / 3)
        switch lighting.effect {
        case .off: return (.clear, 0)
        case .solid, .reactive: return (lighting.color.swiftUI, 1)
        case .breathing: return (lighting.color.swiftUI, pulse)
        case .breathingDual: return ((cycle % 2 == 0 ? lighting.color : lighting.color2).swiftUI, pulse)
        case .breathingRandom: return (Color(hue: Double(cycle * 37 % 100) / 100, saturation: 1, brightness: 1), pulse)
        case .spectrum: return (Color(hue: moves ? (t / 8).truncatingRemainder(dividingBy: 1) : 0.38, saturation: 1, brightness: 1), 1)
        }
    }

    var body: some View {
        TimelineView(.animation(minimumInterval: 1 / 20, paused: !moves)) { context in
            let (color, level) = light(at: context.date.timeIntervalSinceReferenceDate.truncatingRemainder(dividingBy: 86400))
            GeometryReader { g in
                drawing(color: color, level: level * Double(brightness) / 255, u: g.size.width / 100)
            }
        }
        .aspectRatio(100 / 190, contentMode: .fit)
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
        return ZStack {
            // Underglow on the desk: the light strip runs around the rear edge
            Ellipse()
                .fill(RadialGradient(colors: [color.opacity(0.65 * level), color.opacity(0.22 * level), .clear], center: .center,
                                     startRadius: 12 * u, endRadius: 78 * u))
                .frame(width: 168 * u, height: 128 * u).position(x: 50 * u, y: 146 * u)
            // Contact shadow
            shell.fill(Color.black.opacity(0.6)).offset(y: 3 * u).blur(radius: 4 * u)
            // The light strip itself, glowing out from under the rear half
            shell.stroke(glow.opacity(0.9), lineWidth: 3.4 * u).blur(radius: 3.2 * u)
                .mask(LinearGradient(stops: [.init(color: .clear, location: 0.42), .init(color: .white, location: 0.72)], startPoint: .top, endPoint: .bottom))
            // Side buttons, on the left edge
            sideButton(.forward, y: 66, u)
            sideButton(.back, y: 92, u)
            // Shell: matte black, rounded
            shell.fill(LinearGradient(colors: [Color(white: 0.2), Color(white: 0.12), Color(white: 0.07)], startPoint: .top, endPoint: .bottom))
            shell.fill(RadialGradient(colors: [Color.white.opacity(0.11), .clear], center: UnitPoint(x: 0.42, y: 0.6), startRadius: 0, endRadius: 58 * u))
            shell.fill(LinearGradient(stops: [.init(color: .black.opacity(0.5), location: 0), .init(color: .clear, location: 0.24),
                                              .init(color: .clear, location: 0.76), .init(color: .black.opacity(0.55), location: 1)],
                                      startPoint: .leading, endPoint: .trailing))
            // The two main buttons catch a little more light
            shell.fill(LinearGradient(colors: [Color.white.opacity(0.07), .clear], startPoint: .top, endPoint: UnitPoint(x: 0.5, y: 0.41)))
            if lit(.right) {
                Rectangle().fill(accent.opacity(0.5)).frame(width: 50 * u, height: 77 * u).position(x: 75 * u, y: 39 * u).mask(shell)
            }
            // Rim light along the edge
            shell.stroke(LinearGradient(colors: [Color.white.opacity(0.4), Color.white.opacity(0.07), Color.white.opacity(0.16)], startPoint: .top, endPoint: .bottom),
                         lineWidth: 0.7 * u)
            // Seams: down the middle, and where the buttons end
            seam(from: (50, 2), to: (50, 78), u)
            seam(from: (12.5, 78), to: (87.5, 78), u, curve: 3)
            // Scroll wheel in its slot
            RoundedRectangle(cornerRadius: 5 * u, style: .continuous).fill(Color.black)
                .overlay(RoundedRectangle(cornerRadius: 5 * u, style: .continuous).stroke(Color.white.opacity(0.08), lineWidth: 0.6 * u))
                .frame(width: 13 * u, height: 35 * u).position(x: 50 * u, y: 31 * u)
            wheel(u).frame(width: 7.5 * u, height: 28 * u).position(x: 50 * u, y: 31 * u)
                .shadow(color: lit(.middle) ? accent : .clear, radius: 4 * u)
            // DPI button behind the wheel
            RoundedRectangle(cornerRadius: 2.6 * u, style: .continuous).fill(part(.dpi))
                .overlay(RoundedRectangle(cornerRadius: 2.6 * u, style: .continuous).stroke(Color.black.opacity(0.8), lineWidth: 0.7 * u))
                .frame(width: 6 * u, height: 11 * u).position(x: 50 * u, y: 61.5 * u)
                .shadow(color: lit(.dpi) ? accent : .clear, radius: 4 * u)
            // A plain engraved mark on the palm (not Razer's logo)
            Circle().stroke(Color.black.opacity(0.55), lineWidth: 1.6 * u).frame(width: 15 * u, height: 15 * u).position(x: 50 * u, y: 139 * u)
            Circle().stroke(Color.white.opacity(0.07), lineWidth: 0.6 * u).frame(width: 15 * u, height: 15 * u).position(x: 50 * u, y: 139.8 * u)
        }
    }

    private func sideButton(_ b: MouseButton, y: Double, _ u: Double) -> some View {
        Capsule().fill(part(b))
            .overlay(Capsule().stroke(Color.black.opacity(0.85), lineWidth: 0.7 * u))
            .frame(width: 7.5 * u, height: 23 * u).position(x: 9.5 * u, y: y * u)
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
