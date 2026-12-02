// Renders an SVG to square PNGs with AppKit, which draws masks and gradients the way the
// GNOME icons need (Qt's SVG renderer does not). Used by scripts/make-app-icon.sh.
//
//   swift scripts/render-svg.swift INPUT.svg OUTPUT.png PIXELS [OUTPUT.png PIXELS ...]
import AppKit

let arguments = CommandLine.arguments.dropFirst()
guard arguments.count >= 3, arguments.count % 2 == 1 else {
    FileHandle.standardError.write("usage: render-svg.swift INPUT.svg OUTPUT.png PIXELS [OUTPUT.png PIXELS ...]\n".data(using: .utf8)!)
    exit(2)
}
let input = URL(fileURLWithPath: arguments.first!)
guard let image = NSImage(contentsOf: input) else {
    FileHandle.standardError.write("render-svg: cannot read \(input.path)\n".data(using: .utf8)!)
    exit(1)
}

var rest = Array(arguments.dropFirst())
while !rest.isEmpty {
    let output = URL(fileURLWithPath: rest.removeFirst())
    guard let pixels = Int(rest.removeFirst()), pixels > 0,
          let bitmap = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: pixels, pixelsHigh: pixels,
                                        bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
                                        colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0),
          let context = NSGraphicsContext(bitmapImageRep: bitmap) else {
        FileHandle.standardError.write("render-svg: cannot make a bitmap for \(output.path)\n".data(using: .utf8)!)
        exit(1)
    }
    NSGraphicsContext.saveGraphicsState()
    NSGraphicsContext.current = context
    context.imageInterpolation = .high
    image.draw(in: NSRect(x: 0, y: 0, width: pixels, height: pixels), from: .zero, operation: .sourceOver, fraction: 1)
    NSGraphicsContext.restoreGraphicsState()
    guard let png = bitmap.representation(using: .png, properties: [:]) else {
        FileHandle.standardError.write("render-svg: cannot encode \(output.path)\n".data(using: .utf8)!)
        exit(1)
    }
    do {
        try png.write(to: output)
    } catch {
        FileHandle.standardError.write("render-svg: \(error.localizedDescription)\n".data(using: .utf8)!)
        exit(1)
    }
}
