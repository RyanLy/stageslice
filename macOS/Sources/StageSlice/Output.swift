import AVFoundation
import AppKit

@MainActor
final class CanvasView: NSView {
    private let video = AVSampleBufferDisplayLayer()
    private let label = NSTextField(labelWithString: "")

    override init(frame: NSRect) {
        super.init(frame: frame)
        wantsLayer = true
        layer?.backgroundColor = NSColor.black.cgColor
        video.videoGravity = .resizeAspect
        video.frame = bounds
        video.autoresizingMask = [.layerWidthSizable, .layerHeightSizable]
        layer?.addSublayer(video)
        label.font = .systemFont(ofSize: 17, weight: .medium)
        label.textColor = .white
        label.alignment = .center
        label.translatesAutoresizingMaskIntoConstraints = false
        addSubview(label)
        NSLayoutConstraint.activate([
            label.centerXAnchor.constraint(equalTo: centerXAnchor),
            label.centerYAnchor.constraint(equalTo: centerYAnchor),
        ])
        blank("Starting…")
    }

    required init?(coder: NSCoder) { fatalError() }

    func blank(_ message: String) {
        video.isHidden = true
        video.sampleBufferRenderer.flush(removingDisplayedImage: true)
        label.stringValue = message
        label.isHidden = false
    }

    func drawFrame(_ sample: CMSampleBuffer) {
        let renderer = video.sampleBufferRenderer
        if renderer.requiresFlushToResumeDecoding { renderer.flush() }
        guard renderer.isReadyForMoreMediaData else { return }
        let attachments = CMSampleBufferGetSampleAttachmentsArray(sample, createIfNecessary: true)
        if let sampleInfo = (attachments as? [NSMutableDictionary])?.first {
            sampleInfo[kCMSampleAttachmentKey_DisplayImmediately] = true
        }
        renderer.enqueue(sample)
        video.isHidden = false
        label.isHidden = true
    }
}

@MainActor
final class Output: NSObject, NSWindowDelegate {
    let canvas = CanvasView(frame: .zero)
    let window: NSWindow
    var onClose: (() -> Void)?

    init(screen: NSScreen, region: CGRect) {
        // Keep both halves usable when the laptop is open.
        let laptop = NSScreen.screens.first { candidate in
            guard candidate != screen, let id = candidate.monitor?.id else { return false }
            return CGDisplayIsBuiltin(id) != 0
        }
        let safe = (laptop ?? screen).visibleFrame.insetBy(dx: 18, dy: 18)
        let onRight = region.midX <= screen.frame.midX
        let available =
            laptop != nil ? safe.width : (onRight ? safe.maxX - region.maxX : region.minX - safe.minX)
        let width = max(280, min(max(available - 12, safe.width * 0.32), safe.width))
        let scale = min(1, width / region.width, (safe.height - 40) / region.height)
        let size = CGSize(width: region.width * scale, height: region.height * scale)
        window = NSWindow(
            contentRect: CGRect(origin: .zero, size: size),
            styleMask: [.titled, .closable, .resizable], backing: .buffered, defer: false)
        super.init()
        window.title = "StageSlice — Share this window"
        window.isReleasedWhenClosed = false
        window.contentView = canvas
        window.contentAspectRatio = region.size
        window.contentMinSize = CGSize(width: min(200, size.width), height: min(100, size.height))
        window.backgroundColor = .black
        window.delegate = self
        window.isMovableByWindowBackground = true
        window.setFrameTopLeftPoint(
            NSPoint(
                x: onRight ? safe.maxX - window.frame.width : safe.minX,
                y: safe.maxY))
    }

    func windowWillClose(_ notification: Notification) { onClose?() }

    func dismiss() {
        onClose = nil
        canvas.blank("")
        window.close()
    }
}

@MainActor
final class Outline {
    private let window: NSWindow
    init(area: CGRect) {
        window = NSWindow(contentRect: area, styleMask: .borderless, backing: .buffered, defer: false)
        window.isReleasedWhenClosed = false
        window.isOpaque = false
        window.backgroundColor = .clear
        window.hasShadow = false
        window.ignoresMouseEvents = true
        window.level = .statusBar
        window.collectionBehavior = [.canJoinAllSpaces, .fullScreenAuxiliary, .ignoresCycle, .stationary]
        let border = NSView(frame: NSRect(origin: .zero, size: area.size))
        border.wantsLayer = true
        border.layer?.borderColor = NSColor(calibratedRed: 0.28, green: 0.96, blue: 0.78, alpha: 1).cgColor
        border.layer?.borderWidth = 3
        window.contentView = border
        window.setFrame(area, display: true)
        window.orderFrontRegardless()
    }

    func dismiss() { window.close() }
}
