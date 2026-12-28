import AVFoundation
import ScreenCaptureKit
import XCTest

@testable import StageSlice

final class CaptureTests: XCTestCase {
    func testCaptureConfig() {
        let monitor = Monitor(
            id: 42, name: "Ultrawide", frame: CGRect(x: -3440, y: 120, width: 3440, height: 1440), scale: 2)
        let area = Region(index: 1).rect(in: monitor.size)
        let config = configuration(for: monitor, area: area, cursor: false)
        XCTAssertEqual(config.sourceRect, CGRect(x: 1720, y: 0, width: 1720, height: 1440))
        XCTAssertEqual(config.width, 3440)
        XCTAssertEqual(config.height, 2880)
        XCTAssertFalse(config.capturesAudio)
        XCTAssertFalse(config.showsCursor)
    }

    @MainActor
    func testOutput() async throws {
        _ = NSApplication.shared
        let screen = try XCTUnwrap(NSScreen.main)
        let region = Region().rect(in: screen.frame.size)
        let output = Output(screen: screen, region: region)
        defer { output.dismiss() }
        XCTAssertEqual(output.window.title, "StageSlice — Share this window")
        output.window.orderFront(nil)
        let canvas = output.canvas
        let video = try XCTUnwrap(canvas.layer?.sublayers?.compactMap { $0 as? AVSampleBufferDisplayLayer }.first)
        XCTAssertTrue(video.isHidden)
        XCTAssertGreaterThan(video.bounds.width, 0)
        var pixelBuffer: CVPixelBuffer?
        let options = [kCVPixelBufferIOSurfacePropertiesKey: [:]] as CFDictionary
        XCTAssertEqual(
            CVPixelBufferCreate(nil, 256, 144, kCVPixelFormatType_32BGRA, options, &pixelBuffer), kCVReturnSuccess)
        let buffer = try XCTUnwrap(pixelBuffer)
        CVPixelBufferLockBaseAddress(buffer, [])
        memset(CVPixelBufferGetBaseAddress(buffer), 255, CVPixelBufferGetDataSize(buffer))
        CVPixelBufferUnlockBaseAddress(buffer, [])
        let format = try CMVideoFormatDescription(imageBuffer: buffer)
        let timing = CMSampleTimingInfo(
            duration: .invalid, presentationTimeStamp: .zero, decodeTimeStamp: .invalid)
        let sample = try CMSampleBuffer(imageBuffer: buffer, formatDescription: format, sampleTiming: timing)
        let receiver = Receiver(
            handle: { frame in
                if let frame { canvas.drawFrame(frame) } else { canvas.blank("Paused") }
            }, failed: { XCTFail($0.localizedDescription) })
        let attachments = CMSampleBufferGetSampleAttachmentsArray(sample, createIfNecessary: true)
        let metadata = try XCTUnwrap((attachments as? [NSMutableDictionary])?.first)
        metadata[SCStreamFrameInfo.status.rawValue] = SCFrameStatus.complete.rawValue
        receiver.receive(sample)
        try await Task.sleep(for: .milliseconds(250))
        XCTAssertFalse(video.isHidden)
        XCTAssertEqual(video.sampleBufferRenderer.status, .rendering)
        metadata[SCStreamFrameInfo.status.rawValue] = SCFrameStatus.idle.rawValue
        receiver.receive(sample)
        XCTAssertFalse(video.isHidden)
        metadata[SCStreamFrameInfo.status.rawValue] = SCFrameStatus.suspended.rawValue
        receiver.receive(sample)
        XCTAssertTrue(video.isHidden)
    }
}
