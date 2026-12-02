#pragma once

#include <QFileInfo>
#include <QString>

namespace core {

// One item of a folder listing, with what is derived from its type once per
// listing instead of once per view request.
struct FolderEntry {
    QFileInfo info;
    QString iconName; // an icon in assets/icons, without ".svg"
    QString typeName; // for sorting by type, e.g. "plain text document"
    bool image = false; // a thumbnail can be made from the file itself
    bool hidden = false; // listed only because hidden files are shown
};

} // namespace core
