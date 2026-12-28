// swift-tools-version: 5.10
import PackageDescription

let package = Package(
    name: "StageSlice",
    platforms: [.macOS(.v14)],
    targets: [
        .executableTarget(name: "StageSlice", path: "macOS/Sources/StageSlice"),
        .testTarget(
            name: "StageSliceTests", dependencies: ["StageSlice"],
            path: "macOS/Tests/StageSliceTests")
    ]
)
