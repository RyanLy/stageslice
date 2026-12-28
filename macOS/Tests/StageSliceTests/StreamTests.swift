import AppKit
import ScreenCaptureKit
import XCTest

@testable import StageSlice

final class StreamTests: XCTestCase {
    // Capture only this test's own red/blue window. No display permission or desktop pixels needed.
    @MainActor
    func testLiveCrop() async throws {
        guard #available(macOS 14.4, *) else { throw XCTSkip("Requires current-process capture") }
        try XCTSkipIf(
            CGDisplayIsAsleep(CGMainDisplayID()) != 0, "ScreenCaptureKit suspends frames while the display sleeps")
        _ = NSApplication.shared
        let frame = CGRect(x: 50, y: 100, width: 480, height: 240)
        let source = NSWindow(contentRect: frame, styleMask: .borderless, backing: .buffered, defer: false)
        source.isReleasedWhenClosed = false
        source.hasShadow = false
        source.backgroundColor = .red
        let blue = NSView(frame: CGRect(x: 240, y: 0, width: 240, height: 240))
        blue.wantsLayer = true
        blue.layer?.backgroundColor = NSColor.blue.cgColor
        source.contentView?.addSubview(blue)
        source.orderFront(nil)
        defer { source.close() }
        try await Task.sleep(for: .milliseconds(180))
        let content = try await SCShareableContent.currentProcess
        let own = try XCTUnwrap(content.windows.first { $0.windowID == source.windowNumber })
        let filter = SCContentFilter(desktopIndependentWindow: own)
        let monitor = Monitor(id: 0, name: "Test", frame: frame, scale: 1)
        let config = configuration(for: monitor, area: Region(index: 1).rect(in: frame.size), cursor: false)
        config.ignoreShadowsSingleWindow = true
        let ready = expectation(description: "Right half frame")
        var received = false
        let receiver = Receiver(
            handle: { sample in
                guard !received, let buffer = sample?.imageBuffer else { return }
                received = true
                CVPixelBufferLockBaseAddress(buffer, .readOnly)
                defer { CVPixelBufferUnlockBaseAddress(buffer, .readOnly) }
                XCTAssertEqual(CVPixelBufferGetWidth(buffer), 240)
                XCTAssertEqual(CVPixelBufferGetHeight(buffer), 240)
                let base = CVPixelBufferGetBaseAddress(buffer)!.assumingMemoryBound(to: UInt8.self)
                for x in [2, 120, 237] {
                    let pos = CVPixelBufferGetBytesPerRow(buffer) * 120 + x * 4
                    XCTAssertGreaterThan(base[pos], 200)
                    XCTAssertLessThan(base[pos + 2], 50)
                }
                ready.fulfill()
            }, failed: { XCTFail($0.localizedDescription) })
        let stream = SCStream(filter: filter, configuration: config, delegate: receiver)
        try stream.addStreamOutput(receiver, type: .screen, sampleHandlerQueue: .main)
        try await stream.startCapture()
        source.backgroundColor = .systemRed
        await fulfillment(of: [ready], timeout: 4)
        try await stream.stopCapture()
    }
}
