#pragma once

#include <QColor>
#include <QHash>
#include <QString>

namespace theme {

// One theme as read from a file. Tokens the file leaves out are absent here;
// ThemeManager fills them from the built-in theme of the same appearance.
struct ThemeData {
    QString name;
    QString author;
    QString filePath;
    bool dark = false;
    bool user = false;
    bool overridesBuiltin = false;
    QString iconTheme; // optional (format 2): the icon theme the theme asks for
    QHash<QString, QColor> colors;
    QHash<QString, double> metrics;
};

} // namespace theme
