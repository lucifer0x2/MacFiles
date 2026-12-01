#include "SvgRender.h"

#import <AppKit/AppKit.h>

namespace platform {

QImage renderSvg(const QByteArray &svg, const QSize &pixels)
{
    if (svg.isEmpty() || pixels.isEmpty())
        return {};
    @autoreleasepool {
        NSImage *image = [[NSImage alloc] initWithData:[NSData dataWithBytes:svg.constData() length:svg.size()]];
        if (!image)
            return {};
        NSBitmapImageRep *bitmap = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr
                                                                           pixelsWide:pixels.width()
                                                                           pixelsHigh:pixels.height()
                                                                        bitsPerSample:8
                                                                      samplesPerPixel:4
                                                                             hasAlpha:YES
                                                                             isPlanar:NO
                                                                       colorSpaceName:NSDeviceRGBColorSpace
                                                                          bytesPerRow:0
                                                                         bitsPerPixel:0];
        NSGraphicsContext *context = [NSGraphicsContext graphicsContextWithBitmapImageRep:bitmap];
        if (!bitmap || !context)
            return {};
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:context];
        [image drawInRect:NSMakeRect(0, 0, pixels.width(), pixels.height())
                 fromRect:NSZeroRect
                operation:NSCompositingOperationSourceOver
                 fraction:1.0];
        [NSGraphicsContext restoreGraphicsState];

        // The bitmap dies with the pool; hand back a copy of its pixels.
        const QImage view(bitmap.bitmapData, pixels.width(), pixels.height(), bitmap.bytesPerRow,
                          QImage::Format_RGBA8888_Premultiplied);
        return view.copy();
    }
}

} // namespace platform
