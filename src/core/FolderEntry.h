#pragma once

#include <QFileInfo>
#include <QMimeType>
#include <QString>

namespace core {

// One item of a folder listing, with what is derived from its type once per
// listing instead of once per view request.
struct FolderEntry {
    QFileInfo info;
    QString iconName; // an icon in assets/icons, without ".svg"
    QString typeName; // for sorting by type, e.g. "plain text document"
    bool image = false; // a thumbnail can be made from the file itself
    bool package = false; // a folder shown and opened as one item, such as an application
    bool hidden = false; // listed only because hidden files are shown
    int relevance = 0; // of a search hit: higher ranks first
};

} // namespace core

// Only implicitly shared Qt values and plain fields: moving one in memory is safe,
// so inserting into a long list is one memmove instead of one move per item.
Q_DECLARE_TYPEINFO(core::FolderEntry, Q_RELOCATABLE_TYPE);

namespace core {

// The type of a file, taken from its name where it can: reading every file
// would be slow. Names that give no type, and shared libraries (".so",
// ".so.1"), are settled by a look at the content. Folders have the type
// "inode/directory". The answer never depends on which files were asked
// about before. Safe to call from any thread.
QMimeType fileTypeOf(const QFileInfo &info);

// Forgets the types remembered per extension, so a test can resolve files in
// a known order.
void forgetFileTypes();

// The entry for `info` of type `type`. `hiddenShown` tells whether hidden
// files are being shown, which is when `hidden` can be true.
FolderEntry makeEntry(const QFileInfo &info, const QMimeType &type, bool hiddenShown);

} // namespace core
