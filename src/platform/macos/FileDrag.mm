#include "FileDrag.h"

#include <QGuiApplication>
#include <QWindow>

#import <AppKit/AppKit.h>

@interface NautilusDragSource : NSObject <NSDraggingSource>
@property(nonatomic, copy) void (^ended)(void);
@end

// AppKit does not retain a dragging source; sessions in flight are kept here.
static NSMutableSet<NautilusDragSource *> *activeSources()
{
    static NSMutableSet<NautilusDragSource *> *sources = [NSMutableSet set];
    return sources;
}

@implementation NautilusDragSource

- (NSDragOperation)draggingSession:(NSDraggingSession *)session
    sourceOperationMaskForDraggingContext:(NSDraggingContext)context
{
    return NSDragOperationCopy | NSDragOperationMove | NSDragOperationGeneric;
}

- (void)draggingSession:(NSDraggingSession *)session
           endedAtPoint:(NSPoint)screenPoint
              operation:(NSDragOperation)operation
{
    if (self.ended)
        self.ended();
    [activeSources() removeObject:self];
}

@end

namespace platform {

bool beginFileDrag(QWindow *window, const QRectF &itemRect, const QImage &image, const QStringList &paths,
                   std::function<void()> ended)
{
    if (!window || paths.isEmpty() || QGuiApplication::platformName() != QLatin1String("cocoa"))
        return false;
    NSView *view = (__bridge NSView *)reinterpret_cast<void *>(window->winId());
    NSWindow *native = view.window;
    if (!native)
        return false;

    // The picture keeps its pixels; giving it the item's size in points makes
    // it exactly as large as the item on any screen.
    NSImage *picture = nil;
    if (CGImageRef cgImage = image.toCGImage()) {
        picture = [[NSImage alloc] initWithCGImage:cgImage size:NSMakeSize(itemRect.width(), itemRect.height())];
        CGImageRelease(cgImage);
    }

    // Qt's view is flipped, so window coordinates from QML apply unchanged.
    const NSRect frame = NSMakeRect(itemRect.x(), itemRect.y(), itemRect.width(), itemRect.height());
    NSMutableArray<NSDraggingItem *> *items = [NSMutableArray arrayWithCapacity:paths.size()];
    for (const QString &path : paths) {
        NSURL *url = [NSURL fileURLWithPath:path.toNSString()];
        NSDraggingItem *item = [[NSDraggingItem alloc] initWithPasteboardWriter:url];
        // Every file travels with the drag; only the first one carries the picture.
        [item setDraggingFrame:frame contents:items.count == 0 ? picture : nil];
        [items addObject:item];
    }

    // The drag starts a moment after the gesture was recognized, so there is
    // no current mouse event to hand over; build one at the pointer.
    NSEvent *event = [NSEvent mouseEventWithType:NSEventTypeLeftMouseDragged
                                        location:native.mouseLocationOutsideOfEventStream
                                   modifierFlags:NSEvent.modifierFlags
                                       timestamp:NSProcessInfo.processInfo.systemUptime
                                    windowNumber:native.windowNumber
                                         context:nil
                                     eventNumber:0
                                      clickCount:1
                                        pressure:1.0];

    NautilusDragSource *source = [[NautilusDragSource alloc] init];
    source.ended = ^{
        if (ended)
            ended();
    };
    [activeSources() addObject:source];

    NSDraggingSession *session = [view beginDraggingSessionWithItems:items event:event source:source];
    session.animatesToStartingPositionsOnCancelOrFail = YES;
    session.draggingFormation = NSDraggingFormationNone;
    return true;
}

} // namespace platform
