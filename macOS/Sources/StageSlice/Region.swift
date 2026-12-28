import Foundation

enum Layout: String, CaseIterable {
    case halves = "Halves"
    case thirds = "Thirds"
    case wide = "16:9"
    case custom = "Custom"

    var count: Int {
        switch self {
        case .halves: return 2
        case .thirds, .wide: return 3
        case .custom: return 1
        }
    }
}

struct Region: Equatable {
    var layout: Layout = .halves
    var index = 0
    // Custom widths and offsets are percentages of the screen.
    var width = 50
    var offset = 0

    var label: String {
        switch layout {
        case .halves: return index == 0 ? "Left half" : "Right half"
        case .thirds: return ["Left third", "Middle third", "Right third"][index]
        case .wide: return ["Left", "Center", "Right"][index] + " · 16:9"
        case .custom: return "\(width)% width"
        }
    }

    // Work in whole, display-local points so adjacent tiles never overlap.
    func rect(in size: CGSize) -> CGRect {
        let w = Int(size.width)
        let h = Int(size.height)
        switch layout {
        case .halves, .thirds:
            let left = w * index / layout.count
            let right = w * (index + 1) / layout.count
            return CGRect(x: left, y: 0, width: right - left, height: h)
        case .wide:
            let unit = min(w / 16, h / 9)
            return CGRect(
                x: (w - 16 * unit) * index / 2, y: (h - 9 * unit) / 2,
                width: 16 * unit, height: 9 * unit)
        case .custom:
            let left = w * offset / 100
            return CGRect(x: left, y: 0, width: w * (offset + width) / 100 - left, height: h)
        }
    }
}

struct Monitor: Equatable, Identifiable {
    let id: UInt32
    let name: String
    let frame: CGRect
    let scale: CGFloat
    var size: CGSize { frame.size }

    func pixels(_ area: CGRect) -> CGSize {
        CGSize(width: (area.width * scale).rounded(), height: (area.height * scale).rounded())
    }

    // AppKit uses a bottom-left origin. ScreenCaptureKit uses a top-left origin.
    func globalRect(_ area: CGRect) -> CGRect {
        CGRect(
            x: frame.minX + area.minX, y: frame.maxY - area.maxY,
            width: area.width, height: area.height)
    }
}

extension CGSize {
    var dimensions: String { "\(Int(width)) × \(Int(height))" }
}
