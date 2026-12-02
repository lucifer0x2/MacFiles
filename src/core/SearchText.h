#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace core {

// Text prepared for comparison: accents removed, case folded, and some letters
// that carry no accent to remove written as their base letter ("đ" as "d",
// "ø" as "o"), so "Øresund" and "oresund" compare equal. `wordStart` marks the
// characters of `text` that begin a word: the first one, those after a
// character that is neither letter nor digit, a capital after a small letter
// ("myReport") and a change between letters and digits ("photo2024").
struct FoldedText {
    QString text;
    QList<bool> wordStart;
};

FoldedText foldForSearch(const QString &text);

// Matches file names against the words of a query, each of which must appear
// in the name, in any order, after both are folded as above.
//
// The rank follows upstream's range (10 to 50, higher is better) but rewards
// where a word is found rather than only how early: a name that is the query
// ranks 50; a word at the start of the name ranks above one at the start of a
// later word, which ranks above one inside a word; a whole word earns a little
// more, and names with much text the query does not cover lose a little.
class NameMatcher
{
public:
    explicit NameMatcher(const QString &query);

    bool isEmpty() const { return m_words.isEmpty(); }
    // -1 when a word of the query is missing from `name`. A query without
    // words matches every name with the lowest rank.
    int rank(const QString &name) const;

    static constexpr int MinRank = 10;
    static constexpr int MaxRank = 50;

private:
    QStringList m_words; // folded
    QString m_phrase; // the folded words joined by single spaces
};

} // namespace core
