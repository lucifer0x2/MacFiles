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
    QHash<QString, QColor> colors;
    QHash<QString, double> metrics;
};

} // namespace theme
