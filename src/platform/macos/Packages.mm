#include "Packages.h"

#include <QFileInfo>

#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

namespace platform {

bool isPackageExtension(const QString &extension, QString *description)
{
    if (extension.isEmpty())
        return false;
    @autoreleasepool {
        // An extension no app declares gets a dynamic type, which conforms to
        // whatever was asked for; only declared types count.
        UTType *type = [UTType typeWithFilenameExtension:extension.toNSString() conformingToType:UTTypePackage];
        if (!type || type.dynamic || ![type conformsToType:UTTypePackage])
            return false;
        if (description) {
            // The type database writes "application"; Finder's Kind is capitalized.
            QString text = QString::fromNSString(type.localizedDescription);
            if (!text.isEmpty())
                text[0] = text.at(0).toUpper();
            *description = text.isEmpty() ? QStringLiteral("Package") : text;
        }
        return true;
    }
}

QImage fileIcon(const QString &path, const QSize &pixels)
{
    if (pixels.isEmpty() || !QFileInfo::exists(path))
        return {};
    @autoreleasepool {
        NSImage *icon = [NSWorkspace.sharedWorkspace iconForFile:path.toNSString()];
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
        NSGraphicsContext *context = bitmap ? [NSGraphicsContext graphicsContextWithBitmapImageRep:bitmap] : nil;
        if (!icon || !context)
            return {};
        // The icon picks the representation that suits the size drawn.
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:context];
        [icon drawInRect:NSMakeRect(0, 0, pixels.width(), pixels.height())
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
