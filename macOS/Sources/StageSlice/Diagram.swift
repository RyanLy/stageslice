import SwiftUI

extension Color {
    static let mintInk = Color(red: 0.38, green: 0.95, blue: 0.79)
    static let panel = Color(red: 0.094, green: 0.105, blue: 0.128)
    init(rgb: Int) {
        self.init(
            red: Double(rgb >> 16) / 255, green: Double((rgb >> 8) & 255) / 255,
            blue: Double(rgb & 255) / 255)
    }
}

/// An illustration keeps setup private, even before screen recording access.
struct Coast: View {
    var body: some View {
        Canvas { context, size in
            let w = size.width
            let h = size.height
            let full = Path(CGRect(origin: .zero, size: size))
            context.fill(
                full,
                with: .linearGradient(
                    Gradient(colors: [
                        Color(rgb: 0x394f9d), Color(rgb: 0x978add), Color(rgb: 0xffb09c),
                        Color(rgb: 0xffd199), Color(rgb: 0x3953a1),
                    ]), startPoint: .zero, endPoint: CGPoint(x: 0, y: h * 0.95)))
            let sun = CGPoint(x: w * 0.37, y: h * 0.44)
            context.fill(
                full,
                with: .radialGradient(
                    Gradient(colors: [
                        Color(rgb: 0xffc47f).opacity(0.8), .clear,
                    ]), center: sun, startRadius: 0, endRadius: h * 0.62))
            let r = h * 0.119
            context.fill(
                Path(ellipseIn: CGRect(x: sun.x - r, y: sun.y - r, width: r * 2, height: r * 2)),
                with: .color(Color(rgb: 0xfff6d2)))

            func ridge(_ points: [(CGFloat, CGFloat)], _ color: Int) {
                var path = Path()
                path.move(to: CGPoint(x: 0, y: h))
                for (x, y) in points { path.addLine(to: CGPoint(x: x * w, y: y * h)) }
                path.addLine(to: CGPoint(x: w, y: h))
                path.closeSubpath()
                context.fill(path, with: .color(Color(rgb: color)))
            }
            ridge(
                [
                    (0, 0.38), (0.18, 0.56), (0.23, 0.51), (0.38, 0.61), (0.45, 0.56), (0.5, 0.58),
                    (0.62, 0.44), (0.71, 0.5), (0.8, 0.42), (1, 0.52),
                ], 0xa17eab)
            ridge(
                [
                    (0, 0.45), (0.1, 0.46), (0.17, 0.54), (0.24, 0.56), (0.31, 0.63), (0.48, 0.67),
                    (0.57, 0.59), (0.62, 0.58), (0.72, 0.46), (0.75, 0.47), (0.9, 0.31), (1, 0.38),
                ], 0x635d99)
            let lake = Path(CGRect(x: 0, y: h * 0.66, width: w, height: h * 0.34))
            context.fill(
                lake,
                with: .linearGradient(
                    Gradient(colors: [
                        Color(rgb: 0xefafa9), Color(rgb: 0x7b79b4), Color(rgb: 0x475a94),
                    ]), startPoint: CGPoint(x: 0, y: h * 0.66), endPoint: CGPoint(x: 0, y: h)))
            for i in 0..<22 {
                let x = sun.x + sin(CGFloat(i) * 5.4) * w * 0.04
                let y = (0.67 + CGFloat(i) * 0.014) * h
                let width = (cos(CGFloat(i) * 2.2) + 1.3) * w * 0.04
                context.fill(
                    Path(CGRect(x: x - width / 2, y: y, width: width, height: 1.2)),
                    with: .color(.white.opacity(0.45)))
            }
            ridge(
                [
                    (0, 0.33), (0.11, 0.48), (0.17, 0.6), (0.27, 0.65), (0.32, 0.7), (0.08, 0.72),
                    (0.08, 1), (0.8, 1), (0.8, 0.76), (0.53, 0.75), (0.6, 0.69), (0.74, 0.61),
                    (0.84, 0.49), (0.88, 0.49), (1, 0.34),
                ], 0x383e75)
            ridge(
                [
                    (0, 0.54), (0.08, 0.64), (0.14, 0.69), (0.24, 0.8), (0.31, 0.83), (0.12, 0.85),
                    (0.23, 0.96), (0.27, 1), (0.53, 1), (0.59, 0.92), (0.71, 0.83), (0.78, 0.74),
                    (0.89, 0.7), (1, 0.52),
                ], 0x17294b)
        }
    }
}

struct Diagram: View {
    let monitor: Monitor
    @Binding var region: Region

    var body: some View {
        GeometryReader { proxy in
            let size = proxy.size
            let area = region.rect(in: monitor.size)
            let dx = size.width / monitor.size.width
            let dy = size.height / monitor.size.height
            let tile = CGRect(
                x: area.minX * dx, y: area.minY * dy, width: area.width * dx, height: area.height * dy)
            ZStack(alignment: .topLeading) {
                Coast()
                Path { path in
                    path.addRect(CGRect(origin: .zero, size: size))
                    path.addRect(tile)
                }
                .fill(Color.black.opacity(0.57), style: FillStyle(eoFill: true))
                RoundedRectangle(cornerRadius: 9)
                    .strokeBorder(Color.mintInk, lineWidth: 3)
                    .frame(width: tile.width, height: tile.height)
                    .offset(x: tile.minX, y: tile.minY)
                if region.layout == .halves || region.layout == .thirds {
                    HStack(spacing: 0) {
                        ForEach(0..<region.layout.count, id: \.self) { i in
                            let active = i == region.index
                            let name =
                                region.layout == .halves ? ["Left", "Right"][i] : ["Left", "Middle", "Right"][i]
                            Button {
                                region.index = i
                            } label: {
                                HStack(spacing: 5) {
                                    if active { Image(systemName: "checkmark").fontWeight(.bold) }
                                    Text(name).fontWeight(.semibold)
                                }
                                .font(.system(size: 12))
                                .foregroundStyle(active ? Color.panel : .white)
                                .padding(.horizontal, 12).padding(.vertical, 6)
                                .background(active ? Color.mintInk : Color.black.opacity(0.55), in: Capsule())
                                .frame(maxWidth: .infinity, maxHeight: .infinity)
                                .contentShape(Rectangle())
                            }
                            .buttonStyle(.plain)
                            .accessibilityAddTraits(active ? .isSelected : [])
                        }
                    }
                }
            }
            .clipShape(RoundedRectangle(cornerRadius: 10))
            .overlay(RoundedRectangle(cornerRadius: 10).strokeBorder(.white.opacity(0.14)))
        }
        .frame(height: region.layout == .halves ? 138 : 176)
    }
}
