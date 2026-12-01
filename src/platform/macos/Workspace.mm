#include "Workspace.h"

#import <AppKit/AppKit.h>

namespace platform {

void revealInFinder(const QStringList &paths)
{
    NSMutableArray<NSURL *> *urls = [NSMutableArray arrayWithCapacity:paths.size()];
    for (const QString &path : paths)
        [urls addObject:[NSURL fileURLWithPath:path.toNSString()]];
    if (urls.count > 0)
        [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:urls];
}

} // namespace platform
