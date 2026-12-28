import SwiftUI

@main
@MainActor
enum StageSliceApp {
    static func main() {
        let app = NSApplication.shared
        let delegate = Delegate()
        app.delegate = delegate
        app.setActivationPolicy(.regular)
        withExtendedLifetime(delegate) { app.run() }
    }
}

@MainActor
final class Delegate: NSObject, NSApplicationDelegate, NSMenuDelegate {
    private let studio = Studio()
    private var controls: NSWindow!
    private var item: NSStatusItem!

    func applicationDidFinishLaunching(_ notification: Notification) {
        installMenu()
        let root = NSHostingController(rootView: Controls(studio: studio))
        root.sizingOptions = [.preferredContentSize, .intrinsicContentSize]
        controls = NSWindow(contentViewController: root)
        controls.styleMask = [.titled, .closable, .miniaturizable]
        controls.title = "StageSlice"
        controls.titleVisibility = .hidden
        controls.titlebarAppearsTransparent = true
        controls.appearance = NSAppearance(named: .darkAqua)
        controls.backgroundColor = NSColor(Color.panel)
        controls.isReleasedWhenClosed = false
        controls.setContentSize(root.view.fittingSize)
        controls.center()
        studio.showControls = { [weak self] in self?.show() }

        item = NSStatusBar.system.statusItem(withLength: NSStatusItem.squareLength)
        item.button?.image = NSImage(
            systemSymbolName: "rectangle.split.2x1", accessibilityDescription: "StageSlice")
        item.menu = NSMenu()
        item.menu?.delegate = self
        NotificationCenter.default.addObserver(
            self, selector: #selector(refresh), name: NSApplication.didChangeScreenParametersNotification,
            object: nil)
        NSWorkspace.shared.notificationCenter.addObserver(
            self, selector: #selector(sleep), name: NSWorkspace.screensDidSleepNotification, object: nil)
        show()
    }

    private func installMenu() {
        let bar = NSMenu()
        let app = NSMenu(title: "StageSlice")
        let window = NSMenu(title: "Window")
        bar.addItem(withTitle: "StageSlice", action: nil, keyEquivalent: "").submenu = app
        bar.addItem(withTitle: "Window", action: nil, keyEquivalent: "").submenu = window
        app.addItem(
            withTitle: "About StageSlice", action: #selector(NSApplication.orderFrontStandardAboutPanel(_:)),
            keyEquivalent: "")
        app.addItem(.separator())
        app.addItem(withTitle: "Hide StageSlice", action: #selector(NSApplication.hide(_:)), keyEquivalent: "h")
        app.addItem(withTitle: "Quit StageSlice", action: #selector(quit), keyEquivalent: "q").target = self
        window.addItem(withTitle: "Show StageSlice", action: #selector(show), keyEquivalent: "1").target = self
        window.addItem(
            withTitle: "Minimize", action: #selector(NSWindow.performMiniaturize(_:)), keyEquivalent: "m")
        window.addItem(withTitle: "Close", action: #selector(NSWindow.performClose(_:)), keyEquivalent: "w")
        NSApp.mainMenu = bar
        NSApp.windowsMenu = window
    }

    func applicationWillTerminate(_ notification: Notification) {
        studio.showControls = {}
        if studio.state != .idle { studio.stop() }
    }

    @objc private func refresh() {
        studio.refresh()
    }
    @objc private func sleep() {
        if studio.state == .live { studio.pause() } else if studio.state == .starting { studio.stop() }
    }
    @objc func show() {
        NSApp.activate(ignoringOtherApps: true)
        controls.makeKeyAndOrderFront(nil)
    }
    @objc private func pauseOrResume() {
        if studio.state == .live { studio.pause() } else if studio.state == .paused { studio.start() }
    }
    @objc private func stop() { studio.stop() }
    @objc private func quit() { NSApp.terminate(nil) }

    func menuNeedsUpdate(_ menu: NSMenu) {
        menu.removeAllItems()
        func add(_ title: String, _ action: Selector) {
            menu.addItem(withTitle: title, action: action, keyEquivalent: "").target = self
        }
        add("Show StageSlice", #selector(show))
        if studio.state == .paused || studio.state == .live {
            add(studio.state == .paused ? "Resume capture" : "Pause capture", #selector(pauseOrResume))
        }
        if studio.state != .idle { add("Stop capture", #selector(stop)) }
        menu.addItem(.separator())
        add("Quit StageSlice", #selector(quit))
    }

    func applicationShouldHandleReopen(_ sender: NSApplication, hasVisibleWindows flag: Bool) -> Bool {
        show()
        return true
    }
}
