#pragma once

#include "ThemeData.h"

#include <QByteArray>
#include <QList>
#include <QStringList>

#include <optional>

namespace theme {

struct ParseResult {
    std::optional<ThemeData> theme; // empty when the file is rejected
    QStringList problems;           // human-readable, prefixed with the label
};

// Parses one theme file (docs/THEMES.md). `label` names the file in problems.
ParseResult parseTheme(const QByteArray &json, const QString &label);

// Reads every *.json directly inside `directory`, in file-name order.
// A missing directory yields an empty list and no problem.
QList<ThemeData> loadDirectory(const QString &directory, bool user, QStringList *problems);

} // namespace theme
