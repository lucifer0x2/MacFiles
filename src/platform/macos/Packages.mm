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
    // Called on Qt's image-loading threads: Core Graphics only, no
    // NSGraphicsContext, whose current-context state AppKit keeps per thread
    // and documents as unsafe to share.
    @autoreleasepool {
        NSImage *icon = [NSWorkspace.sharedWorkspace iconForFile:path.toNSString()];
        if (!icon)
            return {};
        // One point per pixel, so the icon picks the representation that
        // suits the pixel size asked for (the caller asks for Retina pixels).
        NSRect proposed = NSMakeRect(0, 0, pixels.width(), pixels.height());
        CGImageRef picture = [icon CGImageForProposedRect:&proposed
                                                  context:nil
                                                    hints:@{NSImageHintCTM: [NSAffineTransform transform]}];
        if (!picture)
            return {};

        QImage image(pixels, QImage::Format_RGBA8888_Premultiplied);
        if (image.isNull())
            return {};
        image.fill(Qt::transparent);
        CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
        CGContextRef context = CGBitmapContextCreate(image.bits(), size_t(image.width()), size_t(image.height()), 8,
                                                     size_t(image.bytesPerLine()), space,
                                                     CGBitmapInfo(kCGImageAlphaPremultipliedLast) | kCGBitmapByteOrder32Big);
        CGColorSpaceRelease(space);
        if (!context)
            return {};
        CGContextSetInterpolationQuality(context, kCGInterpolationHigh);
        CGContextDrawImage(context, CGRectMake(0, 0, pixels.width(), pixels.height()), picture);
        CGContextRelease(context);
        return image;
    }
}

} // namespace platform
