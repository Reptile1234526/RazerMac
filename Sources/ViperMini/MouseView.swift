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

    private func fill(_ b: MouseButton) -> Color { highlight == b ? .accentColor : Color(white: 0.27) }

    private func drawing(color: Color, level: Double, u: Double) -> some View {
        ZStack {
            // Light on the desk, from the strip under the rear of the mouse
            Ellipse()
                .fill(RadialGradient(colors: [color.opacity(0.75 * level), color.opacity(0)], center: .center,
                                     startRadius: 20 * u, endRadius: 72 * u))
                .frame(width: 150 * u, height: 130 * u).position(x: 50 * u, y: 145 * u)
            // Side buttons stick out on the left
            Capsule().fill(fill(.forward)).frame(width: 8 * u, height: 23 * u).position(x: 10 * u, y: 66 * u)
            Capsule().fill(fill(.back)).frame(width: 8 * u, height: 23 * u).position(x: 10 * u, y: 91 * u)
            BodyShape().fill(LinearGradient(colors: [Color(white: 0.2), Color(white: 0.09)], startPoint: .top, endPoint: .bottom))
            if highlight == .right {
                Rectangle().fill(Color.accentColor.opacity(0.75)).frame(width: 50 * u, height: 78 * u)
                    .position(x: 76 * u, y: 39 * u).mask(BodyShape())
            }
            BodyShape().stroke(Color(white: 0.36), lineWidth: 1)
            Path { p in
                p.move(to: CGPoint(x: 50 * u, y: 1 * u)); p.addLine(to: CGPoint(x: 50 * u, y: 78 * u))
                p.move(to: CGPoint(x: 13 * u, y: 78 * u)); p.addLine(to: CGPoint(x: 87 * u, y: 78 * u))
            }.stroke(Color(white: 0.04), lineWidth: 1.5)
            Capsule().fill(Color(white: 0.04)).frame(width: 14 * u, height: 36 * u).position(x: 50 * u, y: 31 * u)
            Capsule().fill(fill(.middle)).frame(width: 8 * u, height: 26 * u).position(x: 50 * u, y: 31 * u)
            Capsule().fill(fill(.dpi)).frame(width: 7 * u, height: 14 * u).position(x: 50 * u, y: 62 * u)
            // Palm light: a plain ring, not Razer's logo
            Circle().fill(RadialGradient(colors: [color.opacity(0.5 * level), color.opacity(0)], center: .center,
                                         startRadius: 4 * u, endRadius: 22 * u))
                .frame(width: 44 * u, height: 44 * u).position(x: 50 * u, y: 138 * u)
            Circle().stroke(Color(white: 0.28), lineWidth: 3 * u).frame(width: 18 * u, height: 18 * u).position(x: 50 * u, y: 138 * u)
            Circle().stroke(color.opacity(level), lineWidth: 3 * u).frame(width: 18 * u, height: 18 * u).position(x: 50 * u, y: 138 * u)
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
