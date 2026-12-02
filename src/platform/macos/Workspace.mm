#include "Workspace.h"

#include <QFile>
#include <QProcess>

#include <cerrno>
#include <sys/stat.h>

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

void emptyTrashThroughFinder(QObject *context, std::function<void(bool emptied, const QString &error)> finished)
{
    // osascript sends the Apple Event in a process of its own, so the window
    // stays responsive while Finder works; macOS still asks on behalf of this app.
    auto *process = new QProcess(context);
    QObject::connect(process, &QProcess::finished, context,
                     [process, finished](int code, QProcess::ExitStatus status) {
        process->deleteLater();
        if (status == QProcess::NormalExit && code == 0) {
            finished(true, {});
            return;
        }
        // osascript says "<range>: execution error: <message> (<number>)".
        QString message = QString::fromUtf8(process->readAllStandardError()).trimmed();
        const QString marker = QStringLiteral("execution error: ");
        if (const qsizetype at = message.indexOf(marker); at >= 0)
            message = message.mid(at + marker.size());
        finished(false, message.isEmpty() ? QStringLiteral("Finder did not answer") : message);
    });
    QObject::connect(process, &QProcess::errorOccurred, context, [process, finished](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return; // `finished` follows
        process->deleteLater();
        finished(false, QStringLiteral("osascript could not be started"));
    });
    process->start(QStringLiteral("/usr/bin/osascript"),
                   {QStringLiteral("-e"), QStringLiteral("with timeout of 3600 seconds"), QStringLiteral("-e"),
                    QStringLiteral("tell application \"Finder\" to empty trash"), QStringLiteral("-e"),
                    QStringLiteral("end timeout")});
}

QString fileIdentity(const QString &path, bool *missing)
{
    const QByteArray name = QFile::encodeName(path);
    struct stat info;
    const bool found = lstat(name.constData(), &info) == 0;
    const int failure = found ? 0 : errno;
    if (missing)
        *missing = failure == ENOENT || failure == ENOTDIR;
    if (!found)
        return {};
    return QStringLiteral("%1:%2:%3.%4")
        .arg(info.st_dev)
        .arg(info.st_ino)
        .arg(info.st_birthtimespec.tv_sec)
        .arg(info.st_birthtimespec.tv_nsec);
}

} // namespace platform
