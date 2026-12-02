#include "ImageInfo.h"

#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>

namespace platform {

QSize imagePixelSize(const QString &path)
{
    @autoreleasepool {
        NSURL *url = [NSURL fileURLWithPath:path.toNSString()];
        CGImageSourceRef source = CGImageSourceCreateWithURL((__bridge CFURLRef)url, nullptr);
        if (!source)
            return {};
        // Only the header is read; nothing is decoded or cached.
        NSDictionary *options = @{(__bridge NSString *)kCGImageSourceShouldCache: @NO};
        NSDictionary *properties = CFBridgingRelease(
            CGImageSourceCopyPropertiesAtIndex(source, 0, (__bridge CFDictionaryRef)options));
        CFRelease(source);
        NSNumber *width = properties[(__bridge NSString *)kCGImagePropertyPixelWidth];
        NSNumber *height = properties[(__bridge NSString *)kCGImagePropertyPixelHeight];
        if (!width || !height)
            return {};
        // Orientations 5 to 8 turn the picture a quarter, so it is shown the other way round.
        const int orientation = [properties[(__bridge NSString *)kCGImagePropertyOrientation] intValue];
        const bool turned = orientation >= 5 && orientation <= 8;
        return turned ? QSize(height.intValue, width.intValue) : QSize(width.intValue, height.intValue);
    }
}

} // namespace platform
