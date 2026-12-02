#include "SearchText.h"

#include <algorithm>
#include <cmath>

namespace core {

namespace {

// Letters that Unicode does not decompose into a base letter and an accent.
QChar baseLetter(QChar c)
{
    switch (c.unicode()) {
    case 0x0110: case 0x0111: return QLatin1Char('d'); // Đ đ
    case 0x0141: case 0x0142: return QLatin1Char('l'); // Ł ł
    case 0x00D8: case 0x00F8: return QLatin1Char('o'); // Ø ø
    default: return c;
    }
}

bool isMark(QChar c)
{
    const QChar::Category category = c.category();
    return category == QChar::Mark_NonSpacing || category == QChar::Mark_SpacingCombining
        || category == QChar::Mark_Enclosing;
}

// Ranks of the place where a word is found.
constexpr int AtNameStart = 40;
constexpr int AtWordStart = 32;
constexpr int InsideWord = 20;
constexpr int WholeWordBonus = 4;
constexpr int UncoveredPenalty = 6; // at most, for a name the query hardly covers

} // namespace

FoldedText foldForSearch(const QString &text)
{
    const QString decomposed = text.normalized(QString::NormalizationForm_D);
    FoldedText folded;
    folded.text.reserve(decomposed.size());
    folded.wordStart.reserve(decomposed.size());
    QChar previous;
    for (const QChar c : decomposed) {
        if (isMark(c))
            continue;
        bool start = previous.isNull() || !previous.isLetterOrNumber()
            || (previous.isLower() && c.isUpper()) || (previous.isLetter() && c.isDigit())
            || (previous.isDigit() && c.isLetter());
        folded.text.append(baseLetter(c).toCaseFolded());
        folded.wordStart.append(start && c.isLetterOrNumber());
        previous = c;
    }
    return folded;
}

NameMatcher::NameMatcher(const QString &query)
{
    m_words = foldForSearch(query).text.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    m_phrase = m_words.join(QLatin1Char(' '));
}

int NameMatcher::rank(const QString &name) const
{
    if (m_words.isEmpty())
        return MinRank;
    const FoldedText folded = foldForSearch(name);
    const QString &text = folded.text;
    const qsizetype dot = text.lastIndexOf(QLatin1Char('.'));
    const qsizetype stemLength = dot > 0 ? dot : text.size();
    if (text == m_phrase || QStringView(text).left(stemLength) == m_phrase)
        return MaxRank;

    int total = 0;
    qsizetype covered = 0;
    for (const QString &word : m_words) {
        int best = -1;
        for (qsizetype at = text.indexOf(word); at >= 0; at = text.indexOf(word, at + 1)) {
            int score = at == 0 ? AtNameStart : folded.wordStart.at(at) ? AtWordStart : InsideWord;
            const qsizetype end = at + word.size();
            if (end == text.size() || folded.wordStart.at(end) || !text.at(end).isLetterOrNumber())
                score += WholeWordBonus;
            best = std::max(best, score);
        }
        if (best < 0)
            return -1;
        total += best;
        covered += word.size();
    }
    const double coverage = std::min(1.0, double(covered) / double(std::max<qsizetype>(1, stemLength)));
    const int penalty = int(std::lround(UncoveredPenalty * (1.0 - coverage)));
    return std::clamp(total / int(m_words.size()) - penalty, MinRank, MaxRank - 1);
}

} // namespace core
