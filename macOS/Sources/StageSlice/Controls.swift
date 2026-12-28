import SwiftUI

struct ActionStyle: ButtonStyle {
    var primary = true
    func makeBody(configuration: Configuration) -> some View {
        configuration.label
            .font(.system(size: 14, weight: .semibold))
            .foregroundStyle(primary ? Color.panel : .white)
            .frame(maxWidth: .infinity, minHeight: 42)
            .background(primary ? Color.mintInk : .white.opacity(0.12), in: RoundedRectangle(cornerRadius: 12))
            .opacity(configuration.isPressed ? 0.7 : 1)
            .contentShape(Rectangle())
    }
}

struct Controls: View {
    @ObservedObject var studio: Studio
    @State private var help = false

    var body: some View {
        VStack(spacing: 18) {
            HStack {
                Image(systemName: "rectangle.split.2x1.fill").foregroundStyle(Color.mintInk)
                Text("StageSlice").fontWeight(.semibold)
                Spacer()
                Button {
                    help.toggle()
                } label: {
                    Image(systemName: "questionmark.circle")
                }
                .buttonStyle(.plain).foregroundStyle(.secondary)
                .accessibilityLabel("How to share a region")
                .popover(isPresented: $help) {
                    VStack(alignment: .leading, spacing: 12) {
                        Text("Share part of your screen").font(.headline)
                        Text("1. Select a display and click the part to capture. The picture is a diagram.")
                        Text(
                            "2. Open the share window and check the live view. Move private windows outside the outline."
                        )
                        Text(
                            "3. In your call, share only the window named “StageSlice — Share this window”. Keep it open."
                        )
                        Text(
                            "StageSlice hides its own windows. Other apps and notifications inside the region can appear, even behind StageSlice."
                        ).foregroundStyle(.secondary)
                    }
                    .fixedSize(horizontal: false, vertical: true)
                    .padding(18).frame(width: 305)
                }
            }.font(.system(size: 17))

            if let display = studio.monitor {
                displayMenu(display).disabled(studio.state != .idle)
                selection(display)
                if studio.state == .idle { options } else { liveControls }
            } else {
                Text("Connect a display to choose a region.").padding()
            }
        }
        .padding(.horizontal, 24).padding(.bottom, 24).padding(.top, 6)
        .frame(width: 476)
        .background(Color.panel.ignoresSafeArea())
        .preferredColorScheme(.dark)
        .tint(Color.mintInk)
        .alert("Allow screen recording", isPresented: $studio.needsAccess) {
            Button("Open System Settings") {
                if let url = URL(
                    string: "x-apple.systempreferences:com.apple.preference.security?Privacy_ScreenCapture")
                {
                    NSWorkspace.shared.open(url)
                }
            }
            Button("Cancel", role: .cancel) {}
        } message: {
            Text(
                "Enable StageSlice under Privacy & Security → Screen & System Audio Recording, then reopen it. Video stays on this Mac until you share the window in a call."
            )
        }
        .alert(
            "Capture stopped",
            isPresented: Binding(get: { studio.error != nil }, set: { if !$0 { studio.error = nil } })
        ) {
            Button("OK", role: .cancel) {}
        } message: {
            Text(studio.error ?? "")
        }
    }

    private func displayMenu(_ display: Monitor) -> some View {
        Menu {
            ForEach(Array(studio.monitors.enumerated()), id: \.element.id) { i, monitor in
                Button {
                    studio.selected = monitor.id
                } label: {
                    let name = "\(i+1). \(monitor.name) · \(monitor.pixels(monitor.frame).dimensions)"
                    if monitor.id == studio.selected {
                        Label(name, systemImage: "checkmark")
                    } else {
                        Text(name)
                    }
                }
            }
        } label: {
            HStack(spacing: 9) {
                Image(systemName: "display")
                Text(display.name).fontWeight(.medium).lineLimit(1)
                Spacer()
                Text(display.pixels(display.frame).dimensions).foregroundStyle(.secondary).monospacedDigit()
                Image(systemName: "chevron.up.chevron.down").font(.caption)
            }
            .padding(12)
            .background(.white.opacity(0.065), in: RoundedRectangle(cornerRadius: 10))
            .contentShape(Rectangle())
        }
        .menuStyle(.button).buttonStyle(.plain).menuIndicator(.hidden)
    }

    private func selection(_ display: Monitor) -> some View {
        let region = studio.region
        let size = display.pixels(region.rect(in: display.size))
        return VStack(spacing: 14) {
            if studio.state == .idle {
                Picker(
                    "Layout",
                    selection: Binding(
                        get: { region.layout },
                        set: {
                            studio.region = Region(layout: $0, index: $0 == .wide ? 1 : 0)
                        })
                ) {
                    ForEach(Layout.allCases, id: \.self) { layout in Text(layout.rawValue).tag(layout) }
                }.labelsHidden().pickerStyle(.segmented).controlSize(.large)
            }
            Diagram(monitor: display, region: $studio.region)
            if studio.state == .idle {
                if region.layout == .custom {
                    VStack(spacing: 10) {
                        percentage("Width", value: $studio.region.width, range: 10...95) { value in
                            studio.region.offset = min(studio.region.offset, 100 - value)
                        }
                        percentage("Offset", value: $studio.region.offset, range: 0...(100 - region.width))
                    }
                } else if region.layout == .wide && display.size.width / display.size.height > 16 / 9 {
                    Picker("Position", selection: $studio.region.index) {
                        Text("Left").tag(0)
                        Text("Center").tag(1)
                        Text("Right").tag(2)
                    }.pickerStyle(.segmented)
                }
            }
            HStack {
                Image(systemName: "viewfinder").foregroundStyle(Color.mintInk)
                Text(region.label).fontWeight(.medium)
                Spacer()
                Text("\(size.dimensions) px").foregroundStyle(.secondary).monospacedDigit()
            }
        }
        .disabled(studio.state != .idle)
        .accessibilityHidden(studio.state != .idle)
    }

    private func percentage(
        _ label: String, value: Binding<Int>, range: ClosedRange<Int>,
        onChange: @escaping (Int) -> Void = { _ in }
    ) -> some View {
        HStack {
            Text(label).frame(width: 48, alignment: .leading)
            Slider(
                value: Binding(
                    get: { Double(value.wrappedValue) },
                    set: {
                        value.wrappedValue = Int($0.rounded())
                        onChange(Int($0.rounded()))
                    }), in: Double(range.lowerBound)...Double(range.upperBound)
            )
            .accessibilityLabel(label)
            Text("\(value.wrappedValue)%").monospacedDigit().frame(width: 38, alignment: .trailing)
        }
    }

    private var options: some View {
        VStack(spacing: 16) {
            Divider()
            HStack {
                Toggle("Show cursor", isOn: $studio.cursor)
                Spacer()
                Toggle("Outline region", isOn: $studio.outline)
            }.toggleStyle(.switch).controlSize(.small)
            Button(action: studio.start) {
                Label(
                    studio.region.layout == .halves
                        ? "Share \(studio.region.label.lowercased()) in a window" : "Open share window",
                    systemImage: "macwindow.badge.plus")
            }.buttonStyle(ActionStyle()).keyboardShortcut(.defaultAction)
            Text("In your call, share the StageSlice window only.")
                .foregroundStyle(.secondary).font(.callout)
        }
    }

    private var liveControls: some View {
        VStack(spacing: 14) {
            Divider()
            HStack {
                Circle().fill(studio.state == .live ? Color.mintInk : .orange).frame(width: 8, height: 8)
                Text(
                    studio.state == .starting
                        ? "Starting…" : studio.state == .paused ? "Paused" : "Preview live"
                )
                .fontWeight(.semibold)
                Spacer()
                Button("Show window", action: studio.reveal)
            }
            Text(
                "In your call, choose **Window** and select **StageSlice — Share this window**. Check the preview for private content."
            )
            .fixedSize(horizontal: false, vertical: true).frame(maxWidth: .infinity, alignment: .leading)
            HStack(spacing: 10) {
                if studio.state != .starting {
                    let paused = studio.state == .paused
                    Button {
                        paused ? studio.start() : studio.pause()
                    } label: {
                        Label(paused ? "Resume" : "Pause", systemImage: paused ? "play.fill" : "pause.fill")
                    }.buttonStyle(ActionStyle())
                }
                Button(action: studio.stop) {
                    Label(studio.state == .starting ? "Cancel" : "Stop", systemImage: "stop.fill")
                }.buttonStyle(ActionStyle(primary: false))
            }
        }
    }
}
