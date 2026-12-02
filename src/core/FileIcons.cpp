#include "FileIcons.h"

#include <QStandardPaths>

namespace core {
namespace {

// Folders the system gives a meaning to get their own folder icon.
QString folderIcon(const QString &path)
{
    static const QList<QPair<QStandardPaths::StandardLocation, QString>> special = {
        {QStandardPaths::DesktopLocation, QStringLiteral("user-desktop")},
        {QStandardPaths::DocumentsLocation, QStringLiteral("folder-documents")},
        {QStandardPaths::DownloadLocation, QStringLiteral("folder-download")},
        {QStandardPaths::MusicLocation, QStringLiteral("folder-music")},
        {QStandardPaths::PicturesLocation, QStringLiteral("folder-pictures")},
        {QStandardPaths::MoviesLocation, QStringLiteral("folder-videos")},
        {QStandardPaths::PublicShareLocation, QStringLiteral("folder-publicshare")},
    };
    for (const auto &[location, icon] : special) {
        if (QStandardPaths::writableLocation(location) == path)
            return icon;
    }
    return QStringLiteral("folder");
}

// Type names, or parts of them, and the Adwaita mimetype icon they map to.
// The type database Qt ships on macOS names no generic icons, so these tables
// play the part of the `generic-icon` entries in shared-mime-info. Whole names
// are checked first, then parts; the first match wins and more specific
// entries come first. A part must not occur in unrelated names: "x-sh" would
// also match "x-sharedlib" and "x-shockwave-flash", hence whole names.
struct Rule {
    const char *part;
    const char *icon;
};
constexpr Rule kTypes[] = {
    {"application/x-sh", "text-x-script"},
    {"application/x-shellscript", "text-x-script"}, // the name other databases give it
};
constexpr Rule kRules[] = {
    {"x-zerosize", "text-x-generic"}, // an empty file: shown as text, as upstream does
    {"text/html", "text-html"},
    {"xhtml", "text-html"},
    {"vcard", "x-office-addressbook"},
    {"x509", "application-certificate"},
    {"pkix", "application-certificate"},
    {"pkcs", "application-certificate"},
    {"pgp-keys", "application-certificate"},
    {"font", "font-x-generic"},
    {"spreadsheet-template", "x-office-spreadsheet-template"},
    {"spreadsheetml.template", "x-office-spreadsheet-template"},
    {"presentation-template", "x-office-presentation-template"},
    {"presentationml.template", "x-office-presentation-template"},
    {"text-template", "x-office-document-template"},
    {"wordprocessingml.template", "x-office-document-template"},
    {"spreadsheet", "x-office-spreadsheet"},
    {"ms-excel", "x-office-spreadsheet"},
    {"text/csv", "x-office-spreadsheet"},
    {"iwork-numbers", "x-office-spreadsheet"},
    {"stardivision.calc", "x-office-spreadsheet"},
    {"presentation", "x-office-presentation"},
    {"ms-powerpoint", "x-office-presentation"},
    {"iwork-keynote", "x-office-presentation"},
    {"stardivision.impress", "x-office-presentation"},
    {"opendocument.graphics", "x-office-drawing"},
    {"stardivision.draw", "x-office-drawing"},
    {"ms-visio", "x-office-drawing"}, // not "visio" alone: also in "stardivision", "immervision"
    {"vnd.visio", "x-office-drawing"},
    {"tika-visio", "x-office-drawing"},
    {"wordprocessing", "x-office-document"},
    {"opendocument.text", "x-office-document"},
    {"msword", "x-office-document"},
    {"iwork-pages", "x-office-document"},
    {"stardivision.writer", "x-office-document"},
    {"/pdf", "x-office-document"},
    {"/rtf", "x-office-document"},
    {"epub", "x-office-document"},
    {"postscript", "x-office-document"},
    {"python", "text-x-script"},
    {"javascript", "text-x-script"},
    {"perl", "text-x-script"},
    {"ruby", "text-x-script"},
    {"php", "text-x-script"},
    {"x-lua", "text-x-script"},
    {"x-tcl", "text-x-script"},
    {"applescript", "text-x-script"},
    {"java-archive", "package-x-generic"},
    {"zip", "package-x-generic"}, // also gzip, bzip2, 7z-compressed's siblings
    {"x-tar", "package-x-generic"},
    {"compress", "package-x-generic"},
    {"x-xz", "package-x-generic"},
    {"zstd", "package-x-generic"},
    {"x-rar", "package-x-generic"},
    {"x-cpio", "package-x-generic"},
    {"diskimage", "package-x-generic"},
    {"iso9660", "package-x-generic"},
    {"debian", "package-x-generic"},
    {"x-rpm", "package-x-generic"},
    {"sharedlib", "application-x-sharedlib"},
    {"x-executable", "application-x-executable"},
    {"mach-o-dylib", "application-x-sharedlib"},
    {"mach-o", "application-x-executable"},
    {"x-msdownload", "application-x-executable"},
    {"x-elf", "application-x-executable"},
};

} // namespace

QString iconNameFor(const QFileInfo &info, const QMimeType &mime)
{
    if (info.isDir())
        return folderIcon(info.absoluteFilePath());

    if (mime.isDefault()) {
        if (info.size() == 0) // an empty file: shown as text, as upstream does
            return QStringLiteral("text-x-generic");
        return info.isExecutable() ? QStringLiteral("application-x-executable")
                                   : QStringLiteral("application-x-generic");
    }

    const QString type = mime.name();
    const auto family = [&type](const char *name) { return type.startsWith(QLatin1String(name) + QLatin1Char('/')); };
    // Pictures, sound and video first: their names can hold a part below, as
    // "image/x-emf-compressed" does.
    for (const char *media : {"image", "audio", "video"}) {
        if (family(media))
            return QLatin1String(media) + QStringLiteral("-x-generic");
    }
    for (const Rule &rule : kTypes) {
        if (type == QLatin1String(rule.part))
            return QLatin1String(rule.icon);
    }
    for (const Rule &rule : kRules) {
        if (type.contains(QLatin1String(rule.part)))
            return QLatin1String(rule.icon);
    }
    if (family("text"))
        return QStringLiteral("text-x-generic");
    if (family("model"))
        return QStringLiteral("model");
    // Structured text such as JSON or XML sits under application/.
    if (mime.inherits(QStringLiteral("text/plain")))
        return QStringLiteral("text-x-generic");
    return QStringLiteral("application-x-generic");
}

} // namespace core
