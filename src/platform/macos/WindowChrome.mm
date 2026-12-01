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

    NSButton *close = [native standardWindowButton:NSWindowCloseButton];
    if (!close)
        return 0;
    const NSRect inWindow = [close convertRect:close.bounds toView:nil];
    return 2.0 * (native.frame.size.height - NSMidY(inWindow));
}

void zoomWindow(QWindow *window)
{
    [nativeWindow(window) zoom:nil];
}

} // namespace platform
