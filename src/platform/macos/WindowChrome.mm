#include "WindowChrome.h"

#include <QGuiApplication>
#include <QWindow>

#import <AppKit/AppKit.h>

namespace platform {

namespace {

NSWindow *nativeWindow(QWindow *window)
{
    // Other platform plugins (offscreen, used by tests) have no NSView behind winId().
    if (!window || QGuiApplication::platformName() != QLatin1String("cocoa"))
        return nil;
    NSView *view = (__bridge NSView *)reinterpret_cast<void *>(window->winId());
    return view.window;
}

} // namespace

double installUnifiedTitleBar(QWindow *window)
{
    NSWindow *native = nativeWindow(window);
    if (!native)
        return 0;
    // An empty unified toolbar is the supported way to get the taller title
    // bar; it keeps the buttons native (hover glyphs, tiling menu).
    NSToolbar *toolbar = [[NSToolbar alloc] initWithIdentifier:@"main"];
    toolbar.showsBaselineSeparator = NO;
    native.toolbar = toolbar;
    native.toolbarStyle = NSWindowToolbarStyleUnified;
    native.titleVisibility = NSWindowTitleHidden;
    native.titlebarAppearsTransparent = YES;
    [native layoutIfNeeded];

    // In full screen the toolbar gets a strip of its own, opaque, over the top
    // of the content that is drawn under the title bar. Hide it for that time.
    NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
    [center addObserverForName:NSWindowWillEnterFullScreenNotification object:native queue:nil
                    usingBlock:^(NSNotification *note) { ((NSWindow *)note.object).toolbar.visible = NO; }];
    [center addObserverForName:NSWindowDidExitFullScreenNotification object:native queue:nil
                    usingBlock:^(NSNotification *note) { ((NSWindow *)note.object).toolbar.visible = YES; }];

    NSButton *close = [native standardWindowButton:NSWindowCloseButton];
    if (!close)
        return 0;
    const NSRect inWindow = [close convertRect:close.bounds toView:nil];
    return 2.0 * (native.frame.size.height - NSMidY(inWindow));
}

double windowButtonsWidth(QWindow *window)
{
    NSButton *zoom = [nativeWindow(window) standardWindowButton:NSWindowZoomButton];
    if (!zoom)
        return 0;
    const NSRect close = [[zoom.window standardWindowButton:NSWindowCloseButton] convertRect:zoom.bounds toView:nil];
    // The same space after the last button as before the first.
    return NSMaxX([zoom convertRect:zoom.bounds toView:nil]) + NSMinX(close);
}

void zoomWindow(QWindow *window)
{
    [nativeWindow(window) zoom:nil];
}

} // namespace platform
