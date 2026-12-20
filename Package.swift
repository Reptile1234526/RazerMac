// swift-tools-version:5.9
import PackageDescription

let package = Package(
    name: "ViperMini",
    platforms: [.macOS(.v14)],
    targets: [
        .target(name: "COpenRazer",
                exclude: ["upstream/razermouse_attrs.inc", "attr_table.inc"],
                cSettings: [.headerSearchPath("shim"), .headerSearchPath("upstream"), .headerSearchPath("."),
                            .unsafeFlags(["-w"])],
                linkerSettings: [.linkedFramework("IOKit"), .linkedFramework("CoreFoundation")]),
        .executableTarget(name: "ViperMini", dependencies: ["COpenRazer"]),
    ]
)
