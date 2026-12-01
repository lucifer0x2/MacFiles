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

// The latest left-button press or drag event seen by the app.
static NSEvent *lastPressEvent = nil;

namespace platform {

namespace {

NSView *nativeView(QWindow *window)
{
    if (!window || QGuiApplication::platformName() != QLatin1String("cocoa"))
        return nil;
    return (__bridge NSView *)reinterpret_cast<void *>(window->winId());
}

NSEvent *mouseEvent(NSEventType type, NSWindow *window)
{
    return [NSEvent mouseEventWithType:type
                              location:window.mouseLocationOutsideOfEventStream
                         modifierFlags:NSEvent.modifierFlags
                             timestamp:NSProcessInfo.processInfo.systemUptime
                          windowNumber:window.windowNumber
                               context:nil
                           eventNumber:0
                            clickCount:1
                              pressure:type == NSEventTypeLeftMouseUp ? 0.0 : 1.0];
}

} // namespace

void prepareFileDrags()
{
    static bool installed = false;
    if (installed || QGuiApplication::platformName() != QLatin1String("cocoa"))
        return;
    installed = true;
    [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDown | NSEventMaskLeftMouseDragged
                                          handler:^NSEvent *(NSEvent *event) {
                                              lastPressEvent = event;
                                              return event;
                                          }];
}

void finishFileDragPress(QWindow *window)
{
    NSView *view = nativeView(window);
    if (view.window)
        [view mouseUp:mouseEvent(NSEventTypeLeftMouseUp, view.window)];
}

bool beginFileDrag(QWindow *window, const QRectF &itemRect, const QImage &image, const QStringList &paths,
                   std::function<void()> ended)
{
    NSView *view = nativeView(window);
    NSWindow *native = view.window;
    // Without a held button there is nothing to drag: a session started now
    // would end at once and only make the row flicker.
    if (!native || paths.isEmpty() || (NSEvent.pressedMouseButtons & 1) == 0)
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

    // AppKit ties a session to the press that started it, so hand over the
    // real event of that press. A made-up event is only the fallback.
    NSEvent *event = lastPressEvent.window == native ? lastPressEvent : mouseEvent(NSEventTypeLeftMouseDragged, native);

    NautilusDragSource *source = [[NautilusDragSource alloc] init];
    source.ended = ^{
        if (ended)
            ended();
    };
    [activeSources() addObject:source];

    NSDraggingSession *session = [view beginDraggingSessionWithItems:items event:event source:source];
    if (!session) {
        [activeSources() removeObject:source];
        return false;
    }
    session.animatesToStartingPositionsOnCancelOrFail = YES;
    session.draggingFormation = NSDraggingFormationNone;
    return true;
}

} // namespace platform
