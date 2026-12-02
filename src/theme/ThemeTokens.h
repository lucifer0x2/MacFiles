#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// The token vocabulary of a theme file. docs/THEMES.md documents every entry.
namespace theme {

// The version written by this build; every version from kOldestFormatVersion on is read.
// 2 added the optional "iconTheme" field.
inline constexpr int kFormatVersion = 2;
inline constexpr int kOldestFormatVersion = 1;

struct NumberToken {
    QString name;
    double min;
    double max;
};

const QStringList &colorTokens();
const QList<NumberToken> &numberTokens();

} // namespace theme
