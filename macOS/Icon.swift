import AppKit

let directory = URL(fileURLWithPath: CommandLine.arguments[1], isDirectory: true)
let ink = NSColor(srgbRed: 0.045, green: 0.092, blue: 0.18, alpha: 1)
let mint = NSColor(srgbRed: 0.32, green: 1, blue: 0.79, alpha: 1)
let blue = NSColor(srgbRed: 0.16, green: 0.71, blue: 0.92, alpha: 1)

func rounded(_ x: CGFloat, _ y: CGFloat, _ w: CGFloat, _ h: CGFloat, _ radius: CGFloat) -> NSBezierPath {
    NSBezierPath(roundedRect: NSRect(x: x, y: y, width: w, height: h), xRadius: radius, yRadius: radius)
}

for size in [16, 32, 128, 256, 512] {
    for scale in [1, 2] {
        let n = size * scale
        let bitmap = NSBitmapImageRep(
            bitmapDataPlanes: nil, pixelsWide: n, pixelsHigh: n, bitsPerSample: 8,
            samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
            colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
        let context = NSGraphicsContext(bitmapImageRep: bitmap)!
        NSGraphicsContext.saveGraphicsState()
        NSGraphicsContext.current = context
        let factor = CGFloat(n) / 1024
        context.cgContext.scaleBy(x: factor, y: factor)
        let base = rounded(98, 98, 828, 828, 185)
        NSGraphicsContext.saveGraphicsState()
        let shadow = NSShadow()
        shadow.shadowOffset = NSSize(width: 0, height: -14)
        shadow.shadowBlurRadius = 24
        shadow.shadowColor = NSColor.black.withAlphaComponent(0.35)
        shadow.set()
        ink.setFill()
        base.fill()
        NSGraphicsContext.restoreGraphicsState()
        NSGradient(starting: ink, ending: NSColor(srgbRed: 0.18, green: 0.25, blue: 0.4, alpha: 1))!.draw(
            in: base, angle: 75)
        NSColor.white.withAlphaComponent(0.22).setStroke()
        base.lineWidth = 6
        base.stroke()
        let left = rounded(199, 301, 288, 422, 59)
        NSGradient(starting: blue, ending: mint)!.draw(in: left, angle: 65)
        let right = rounded(554, 318, 253, 388, 45)
        right.lineWidth = 34
        mint.withAlphaComponent(0.7).setStroke()
        right.stroke()
        NSGraphicsContext.restoreGraphicsState()
        let suffix = scale == 1 ? "" : "@2x"
        let url = directory.appendingPathComponent("icon_\(size)x\(size)\(suffix).png")
        try bitmap.representation(using: .png, properties: [:])!.write(to: url)
    }
}
