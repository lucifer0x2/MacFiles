#pragma once

#include "ThemeData.h"

#include <QByteArray>
#include <QList>
#include <QStringList>

#include <optional>

namespace theme {

// The longest theme (and icon theme) name a file may give, after trimming.
inline constexpr int kMaxNameLength = 64;

struct ParseResult {
    std::optional<ThemeData> theme; // empty when the file is rejected
    QStringList problems;           // human-readable, prefixed with the label
};

// Parses one theme file (docs/THEMES.md). `label` names the file in problems.
// Reads every format version from kOldestFormatVersion to kFormatVersion.
ParseResult parseTheme(const QByteArray &json, const QString &label);

// A theme file of the current format version with what `theme` holds.
QByteArray themeJson(const ThemeData &theme);

// Reads every *.json directly inside `directory`, in file-name order.
// A missing directory yields an empty list and no problem.
QList<ThemeData> loadDirectory(const QString &directory, bool user, QStringList *problems);

} // namespace theme
