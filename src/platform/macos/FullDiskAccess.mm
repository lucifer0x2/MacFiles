#include "FullDiskAccess.h"

#include "Workspace.h"

#include <QByteArray>
#include <QString>

#include <cerrno>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>

#import <AppKit/AppKit.h>

namespace platform {
namespace {

enum class Answer { Readable, Refused, Absent };

Answer tryRead(const QString &path, bool directory)
{
    const QByteArray native = path.toUtf8();
    if (directory) {
        if (DIR *dir = opendir(native.constData())) {
            closedir(dir);
            return Answer::Readable;
        }
    } else {
        const int fd = open(native.constData(), O_RDONLY);
        if (fd >= 0) {
            close(fd);
            return Answer::Readable;
        }
    }
    // EPERM is the privacy protection; EACCES would be plain file permissions,
    // which none of the paths below have for their owner.
    return errno == EPERM || errno == EACCES ? Answer::Refused : Answer::Absent;
}

} // namespace

bool hasFullDiskAccess()
{
    // The system's privacy database exists on every Mac since 10.14 and is
    // readable by everyone (0644, in a 0755 folder), so only the Full Disk
    // Access protection can refuse it, with EPERM. Reading it opens nothing
    // and asks nothing. The other two are what Full Disk Access also guards,
    // for a system that moved the database: Safari's data, which every user
    // has, and a container of an app that ships with macOS. The user's real
    // home is used, not HOME, which a test instance points elsewhere.
    const QString home = userHomePath();
    const struct {
        QString path;
        bool directory;
    } probes[] = {
        {QStringLiteral("/Library/Application Support/com.apple.TCC/TCC.db"), false},
        {home + QStringLiteral("/Library/Safari"), true},
        {home + QStringLiteral("/Library/Containers/com.apple.stocks"), true},
    };
    for (const auto &probe : probes) {
        switch (tryRead(probe.path, probe.directory)) {
        case Answer::Readable:
            return true;
        case Answer::Refused:
            return false;
        case Answer::Absent:
            break;
        }
    }
    return true;
}

void openFullDiskAccessSettings()
{
    // This address works from macOS 10.14 through the System Settings of 13 and later.
    NSURL *url = [NSURL URLWithString:@"x-apple.systempreferences:com.apple.preference.security?Privacy_AllFiles"];
    [NSWorkspace.sharedWorkspace openURL:url];
}

} // namespace platform
