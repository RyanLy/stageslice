import XCTest

@testable import StageSlice

final class RegionTests: XCTestCase {
    func testAW3926QWHalvesAtNativeAndRetinaScale() {
        for scale: CGFloat in [1, 2] {
            let frame = CGRect(x: -5120 / scale, y: -220, width: 5120 / scale, height: 2160 / scale)
            let display = Monitor(id: 10, name: "AW3926QW", frame: frame, scale: scale)
            let left = display.globalRect(Region(index: 0).rect(in: display.size))
            let right = display.globalRect(Region(index: 1).rect(in: display.size))
            XCTAssertEqual(left.maxX, right.minX)
            XCTAssertEqual(left.union(right), frame)
            for half in [left, right] {
                XCTAssertEqual(display.pixels(half), CGSize(width: 2560, height: 2160))
            }
        }
    }

    func testUltrawide() {
        let size = CGSize(width: 3440, height: 1440)
        XCTAssertEqual(Region().rect(in: size), CGRect(x: 0, y: 0, width: 1720, height: 1440))
        XCTAssertEqual(Region(index: 1).rect(in: size), CGRect(x: 1720, y: 0, width: 1720, height: 1440))
        XCTAssertEqual(
            Region(layout: .wide, index: 1).rect(in: size),
            CGRect(x: 440, y: 0, width: 2560, height: 1440))
    }

    func testNoGapsOrOverlap() {
        for width in [1365, 1470, 3440, 3841, 5120] {
            for layout in [Layout.halves, .thirds] {
                let size = CGSize(width: width, height: 1440)
                var edge: CGFloat = 0
                for i in 0..<layout.count {
                    let area = Region(layout: layout, index: i).rect(in: size)
                    XCTAssertEqual(area.minX, edge)
                    XCTAssertEqual(area.height, size.height)
                    edge = area.maxX
                }
                XCTAssertEqual(edge, size.width)
            }
        }
    }

    func testCustomStaysInsideDisplay() {
        let size = CGSize(width: 3441, height: 1440)
        for width in 10...95 {
            for offset in 0...(100 - width) {
                let region = Region(layout: .custom, width: width, offset: offset)
                XCTAssertTrue(CGRect(origin: .zero, size: size).contains(region.rect(in: size)))
            }
        }
    }

    func testSecondaryDisplayAndRetina() {
        let display = Monitor(
            id: 1, name: "Test", frame: CGRect(x: -1600, y: 200, width: 1600, height: 1000), scale: 2)
        let area = Region(layout: .wide, index: 1).rect(in: display.size)
        XCTAssertEqual(display.globalRect(area), CGRect(x: -1600, y: 250, width: 1600, height: 900))
        XCTAssertEqual(display.pixels(area), CGSize(width: 3200, height: 1800))
        XCTAssertEqual(display.globalRect(CGRect(x: 0, y: 0, width: 80, height: 50)).minY, 1150)
    }
}
