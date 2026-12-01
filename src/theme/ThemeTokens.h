#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// The token vocabulary of a theme file. docs/THEMES.md documents every entry.
namespace theme {

inline constexpr int kFormatVersion = 1;

struct NumberToken {
    QString name;
    double min;
    double max;
};

const QStringList &colorTokens();
const QList<NumberToken> &numberTokens();

} // namespace theme
