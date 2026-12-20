// swift-tools-version:5.9
import PackageDescription

let package = Package(
    name: "ViperMini",
    platforms: [.macOS(.v14)],
    targets: [
        .target(name: "CRazer", linkerSettings: [.linkedFramework("IOKit"), .linkedFramework("CoreFoundation")]),
        .executableTarget(name: "ViperMini", dependencies: ["CRazer"]),
    ]
)
