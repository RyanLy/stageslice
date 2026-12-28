# StageSlice

Share one part of your screen in a video call. Keep your demo on the left and your notes on the right. Switch between apps inside the shared area without changing what you share in the call.

[Website and demo](https://ryanly.github.io/stageslice/) · [Download for Mac](https://github.com/RyanLy/stageslice/releases/latest/download/StageSlice-macOS-universal.zip) · [Download for Windows](https://github.com/RyanLy/stageslice/releases/latest/download/StageSlice-Windows-x64.exe) · [Release notes and checksums](https://github.com/RyanLy/stageslice/releases/latest)

<img src="docs/mac-halves.png" width="340" alt="StageSlice on Mac with the left half of the display selected for sharing">

## Get started

- **Mac** · Requires macOS 14 or later, Apple silicon or Intel. Unzip the download, move StageSlice to Applications, and open it. Allow Screen Recording when prompted.
- **Windows** · Requires Windows 10 21H2 or later on x64. Run the portable EXE. No installation or driver is needed.

These are preview builds. The Mac app is ad hoc signed and hasn't been notarized. The Windows app is unsigned. Your system may warn you or block launch.

## Share a region

1. Arrange your windows as usual. Choose your monitor and select **Halves → Left** or **Right**. You can also choose **Thirds**, **16:9** or **Custom**.
2. Open the share window. Check the live preview and keep it open. On Windows, keep the entire share window outside the selected area.
3. In your meeting app, choose **Window → StageSlice — Share this window**. Sharing your whole screen exposes both halves.
4. Use **Pause** to blank the window and **Resume** to continue. When finished, end sharing in your call and click **Stop** in StageSlice.

> [!IMPORTANT]
> Anything inside the region can appear, including notifications and windows that cross the boundary. Move private content away and check the meeting preview before presenting.

StageSlice leaves your displays and window layout alone. It creates the preview locally without capturing audio, saving a recording or sending video over the network. Your meeting app handles sharing.

## Troubleshooting

- **Mac keeps asking for permission** — In System Settings → Privacy & Security, enable StageSlice under Screen & System Audio Recording or Screen Recording. Quit with ⌘Q and reopen.
- **Windows preview goes blank** — Move the share window away from the capture area, choose a smaller region or use a second display.
- **People see a frozen image** — Keep the share window visible and try Pause, then Resume. Protected video may appear black.

## Build from source

Run from the repository root. No third-party libraries are required.

**Mac** · Use Xcode with Swift 5.10 or later and the macOS 14.4 SDK or later.

```sh
swift test
./Scripts/build.sh
open dist/StageSlice.app
```

**Windows** · Use Visual Studio 2022 with Desktop development with C++, the Windows SDK and CMake. The window test briefly captures part of the local desktop. Run it in a clean session.

```powershell
cmake -S windows -B windows/build -A x64
cmake --build windows/build --config Release --parallel
ctest --test-dir windows/build -C Release --output-on-failure
.\windows\build\Release\StageSlice.exe
```

## License

StageSlice is open source under the [MIT License](LICENSE).
