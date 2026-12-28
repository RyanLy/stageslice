import SwiftUI
import XCTest

@testable import StageSlice

final class ControlsTests: XCTestCase {
    @MainActor
    func testControlsFitEveryLayout() async throws {
        _ = NSApplication.shared
        let studio = Studio()
        let root = NSHostingController(rootView: Controls(studio: studio))
        root.sizingOptions = [.preferredContentSize, .intrinsicContentSize]
        let window = NSWindow(contentViewController: root)
        window.styleMask = [.titled, .closable, .miniaturizable]
        window.appearance = NSAppearance(named: .darkAqua)
        window.isReleasedWhenClosed = false
        window.setContentSize(root.view.fittingSize)
        window.orderFront(nil)
        defer { window.close() }
        for layout in Layout.allCases {
            studio.region = Region(layout: layout)
            try await Task.sleep(for: .milliseconds(180))
            let view = root.view
            XCTAssertEqual(view.bounds.width, 476, accuracy: 1)
            XCTAssertEqual(view.bounds.height, view.fittingSize.height, accuracy: 1)
            if let dir = ProcessInfo.processInfo.environment["STAGESLICE_SNAPSHOTS"] {
                let image = try XCTUnwrap(view.bitmapImageRepForCachingDisplay(in: view.bounds))
                view.cacheDisplay(in: view.bounds, to: image)
                let data = try XCTUnwrap(image.representation(using: .png, properties: [:]))
                try data.write(
                    to: URL(fileURLWithPath: dir).appendingPathComponent(
                        "\(layout.rawValue).png"))
            }
        }
    }
}
