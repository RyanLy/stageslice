import AppKit
import ScreenCaptureKit

extension NSScreen {
    var monitor: Monitor? {
        guard let id = deviceDescription[NSDeviceDescriptionKey("NSScreenNumber")] as? UInt32 else { return nil }
        return Monitor(id: id, name: localizedName, frame: frame, scale: backingScaleFactor)
    }
}

enum CaptureError: LocalizedError {
    case changed, cannotExclude, noFrames
    var errorDescription: String? {
        switch self {
        case .changed: return "Display settings changed. Check the selected region and start again."
        case .cannotExclude: return "StageSlice couldn't exclude its own windows. Reopen StageSlice and try again."
        case .noFrames: return "No video received. Check screen recording access and try again."
        }
    }
}

func configuration(for monitor: Monitor, area: CGRect, cursor: Bool) -> SCStreamConfiguration {
    let config = SCStreamConfiguration()
    let pixels = monitor.pixels(area)
    config.sourceRect = area
    config.width = Int(pixels.width)
    config.height = Int(pixels.height)
    config.minimumFrameInterval = CMTime(value: 1, timescale: 30)
    config.showsCursor = cursor
    config.capturesAudio = false
    config.queueDepth = 4
    config.pixelFormat = kCVPixelFormatType_32BGRA
    return config
}

final class Receiver: NSObject, SCStreamOutput, SCStreamDelegate {
    let handle: @MainActor (CMSampleBuffer?) -> Void
    let failed: @MainActor (Error) -> Void

    init(handle: @escaping @MainActor (CMSampleBuffer?) -> Void, failed: @escaping @MainActor (Error) -> Void) {
        self.handle = handle
        self.failed = failed
    }

    // The sample queue is explicitly the main queue. Rendering uses the GPU-backed display layer.
    func stream(_ stream: SCStream, didOutputSampleBuffer sample: CMSampleBuffer, of type: SCStreamOutputType) {
        guard type == .screen else { return }
        MainActor.assumeIsolated { receive(sample) }
    }

    @MainActor
    func receive(_ sample: CMSampleBuffer) {
        guard sample.isValid,
            let info = CMSampleBufferGetSampleAttachmentsArray(sample, createIfNecessary: false)
                as? [[SCStreamFrameInfo: Any]],
            let raw = info.first?[.status] as? Int, let status = SCFrameStatus(rawValue: raw)
        else { return }
        switch status {
        case .complete where sample.imageBuffer != nil: handle(sample)
        case .blank, .suspended, .stopped: handle(nil)
        default: break
        }
    }

    func stream(_ stream: SCStream, didStopWithError error: Error) {
        DispatchQueue.main.async { self.failed(error) }
    }
}

@MainActor
final class Studio: ObservableObject {
    enum State { case idle, starting, live, paused }
    @Published private(set) var state: State = .idle
    @Published private(set) var monitors: [Monitor] = []
    @Published var selected: UInt32 = 0
    @Published var region = Region()
    @Published var cursor = true
    @Published var outline = true
    @Published var error: String?
    @Published var needsAccess = false
    var monitor: Monitor? { monitors.first { $0.id == selected } }
    var showControls: () -> Void = {}

    private var output: Output?
    private var guide: Outline?
    private var stream: SCStream?
    private var receiver: Receiver?
    private var generation = 0

    init() { refresh() }

    func refresh() {
        let before = monitor
        monitors = NSScreen.screens.compactMap(\.monitor)
        if monitor == nil {
            selected = monitors.max { $0.size.width < $1.size.width }?.id ?? 0
        }
        if state != .idle && before != monitor { fail(CaptureError.changed) }
    }

    func start() {
        guard state == .idle || state == .paused, let display = monitor else { return }
        state = .starting
        error = nil
        needsAccess = false
        generation += 1
        let token = generation
        Task { [self] in
            do {
                guard CGPreflightScreenCaptureAccess() || CGRequestScreenCaptureAccess() else {
                    if generation == token { requestAccess() }
                    return
                }
                let sources = try await SCShareableContent.excludingDesktopWindows(
                    false, onScreenWindowsOnly: true)
                guard generation == token else { return }
                guard let source = sources.displays.first(where: { $0.displayID == display.id }),
                    source.width == Int(display.size.width), source.height == Int(display.size.height),
                    let screen = NSScreen.screens.first(where: { $0.monitor == display })
                else { throw CaptureError.changed }
                guard
                    let app = sources.applications.first(where: {
                        $0.processID == ProcessInfo.processInfo.processIdentifier
                    })
                else { throw CaptureError.cannotExclude }

                let filter = SCContentFilter(display: source, excludingApplications: [app], exceptingWindows: [])
                let area = region.rect(in: display.size)
                let config = configuration(for: display, area: area, cursor: cursor)
                let sink = Receiver(
                    handle: { [weak self] frame in
                        guard let self, generation == token else { return }
                        if let frame {
                            output?.canvas.drawFrame(frame)
                            if state == .starting { state = .live }
                        } else if state == .live {
                            pause()
                        }
                    },
                    failed: { [weak self] error in
                        guard let self, generation == token else { return }
                        fail(error)
                    })
                let capture = SCStream(filter: filter, configuration: config, delegate: sink)
                try capture.addStreamOutput(sink, type: .screen, sampleHandlerQueue: .main)
                receiver = sink
                stream = capture
                let global = display.globalRect(area)
                if output == nil {
                    let view = Output(screen: screen, region: global)
                    view.onClose = { [weak self] in
                        self?.output = nil
                        self?.stop()
                    }
                    output = view
                    view.window.orderFront(nil)
                }
                if outline { guide = Outline(area: global) }
                try await capture.startCapture()
                guard generation == token else {
                    try? await capture.stopCapture()
                    return
                }
                try await Task.sleep(for: .seconds(6))
                if generation == token && state == .starting { fail(CaptureError.noFrames) }
            } catch {
                guard generation == token else { return }
                if (error as? SCStreamError)?.code == .userDeclined { requestAccess() } else { fail(error) }
            }
        }
    }

    private func disconnect() {
        generation += 1
        if let stream { stream.stopCapture(completionHandler: { _ in }) }
        stream = nil
        receiver = nil
        guide?.dismiss()
        guide = nil
    }

    func pause() {
        guard state == .live else { return }
        disconnect()
        output?.canvas.blank("Paused")
        state = .paused
    }

    func stop() {
        disconnect()
        output?.dismiss()
        output = nil
        state = .idle
        showControls()
    }

    func reveal() { output?.window.makeKeyAndOrderFront(nil) }

    private func fail(_ failure: Error) {
        stop()
        error = failure.localizedDescription
    }

    private func requestAccess() {
        stop()
        needsAccess = true
    }
}
