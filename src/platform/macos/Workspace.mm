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

bool isEjectable(const QString &path)
{
    NSURL *url = [NSURL fileURLWithPath:path.toNSString()];
    NSDictionary<NSURLResourceKey, id> *values =
        [url resourceValuesForKeys:@[NSURLVolumeIsEjectableKey, NSURLVolumeIsRemovableKey, NSURLVolumeIsInternalKey]
                             error:nil];
    if (!values)
        return false;
    NSNumber *internal = values[NSURLVolumeIsInternalKey];
    return [values[NSURLVolumeIsEjectableKey] boolValue] || [values[NSURLVolumeIsRemovableKey] boolValue]
        || (internal && !internal.boolValue);
}

bool ejectVolume(const QString &path, QString *error)
{
    NSError *failure = nil;
    NSURL *url = [NSURL fileURLWithPath:path.toNSString()];
    if ([NSWorkspace.sharedWorkspace unmountAndEjectDeviceAtURL:url error:&failure])
        return true;
    if (error)
        *error = QString::fromNSString(failure.localizedDescription);
    return false;
}

QString userHomePath()
{
    return QString::fromNSString(NSHomeDirectoryForUser(NSUserName()));
}

bool emptyTrashThroughFinder(QString *error)
{
    NSAppleScript *script = [[NSAppleScript alloc] initWithSource:
        @"with timeout of 3600 seconds\ntell application \"Finder\" to empty trash\nend timeout"];
    NSDictionary<NSString *, id> *failure = nil;
    if ([script executeAndReturnError:&failure])
        return true;
    if (error) {
        NSString *message = failure[NSAppleScriptErrorMessage];
        *error = message ? QString::fromNSString(message) : QStringLiteral("Finder did not answer");
    }
    return false;
}

} // namespace platform
