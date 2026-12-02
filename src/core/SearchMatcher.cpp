#include "SearchMatcher.h"

#include <algorithm>
#include <initializer_list>

namespace core {

namespace {

// True when `type` or a type it derives from starts with one of `prefixes`.
bool isOf(const QMimeType &type, std::initializer_list<QLatin1StringView> prefixes)
{
    QStringList names = type.allAncestors();
    names.prepend(type.name());
    for (const QString &name : std::as_const(names)) {
        for (const QLatin1StringView prefix : prefixes) {
            if (name.startsWith(prefix))
                return true;
        }
    }
    return false;
}

QDateTime dateOf(const QFileInfo &info, SearchDateField field)
{
    switch (field) {
    case SearchDateField::Used: return info.lastRead();
    case SearchDateField::Created: return info.birthTime();
    case SearchDateField::Modified: break;
    }
    return info.lastModified();
}

} // namespace

using namespace Qt::Literals::StringLiterals;

SearchMatcher::SearchMatcher(const SearchQuery &query, const QDateTime &now)
    : m_query(query), m_names(query.text), m_now(now), m_since(periodStart(query.period, now))
{
}

std::optional<FolderEntry> SearchMatcher::hit(const QString &path, int depth) const
{
    const int rank = m_names.rank(path.mid(path.lastIndexOf(QLatin1Char('/')) + 1));
    if (rank < 0)
        return std::nullopt;
    const QFileInfo info(path);
    if (!info.exists() && !info.isSymLink())
        return std::nullopt; // gone since it was listed
    if (!m_query.showHidden && info.isHidden())
        return std::nullopt;
    if (m_since.isValid()) {
        const QDateTime date = dateOf(info, m_query.dateField);
        if (!date.isValid() || date < m_since)
            return std::nullopt;
    }
    const QMimeType type = fileTypeOf(info);
    if (!hasType(m_query.types, info, type))
        return std::nullopt;
    FolderEntry entry = makeEntry(info, type, m_query.showHidden);
    entry.relevance = relevance(depth, std::max(info.lastModified(), info.lastRead()), rank, m_now);
    return entry;
}

int SearchMatcher::relevance(int depth, const QDateTime &lastUsed, int nameRank, const QDateTime &now)
{
    const int proximity = depth < 10 ? 10000 - 1000 * depth : 0;
    int recency = 0;
    if (depth > 0 && lastUsed.isValid()) {
        const qint64 days = lastUsed.daysTo(now);
        recency = days <= 1 ? 100 : days <= 7 ? 70 : days <= 14 ? 50 : days <= 30 ? 30 : days <= 90 ? 10 : 0;
    }
    return proximity + recency + std::min(500, 10 * nameRank);
}

bool SearchMatcher::ranksBefore(const FolderEntry &a, const FolderEntry &b)
{
    if (a.relevance != b.relevance)
        return a.relevance > b.relevance;
    return a.info.absoluteFilePath() < b.info.absoluteFilePath();
}

bool SearchMatcher::hasType(int types, const QFileInfo &info, const QMimeType &type)
{
    if (types == AnyType)
        return true;
    if (info.isDir())
        return types & FolderType;
    return ((types & AudioType) && isOf(type, {"audio/"_L1}))
        || ((types & VideoType) && isOf(type, {"video/"_L1}))
        || ((types & ImageType) && isOf(type, {"image/"_L1}))
        || ((types & PdfType)
            && isOf(type, {"application/pdf"_L1, "application/postscript"_L1, "application/x-dvi"_L1, "image/x-eps"_L1}))
        || ((types & SpreadsheetType)
            && isOf(type, {"application/vnd.ms-excel"_L1, "application/vnd.openxmlformats-officedocument.spreadsheetml"_L1,
                           "application/vnd.oasis.opendocument.spreadsheet"_L1, "application/vnd.apple.numbers"_L1,
                           "application/x-iwork-numbers"_L1, "text/csv"_L1}))
        || ((types & DocumentType)
            && isOf(type, {"application/msword"_L1, "application/vnd.ms-word"_L1, "application/vnd.ms-powerpoint"_L1,
                           "application/vnd.openxmlformats-officedocument.wordprocessingml"_L1,
                           "application/vnd.openxmlformats-officedocument.presentationml"_L1,
                           "application/vnd.oasis.opendocument.text"_L1, "application/vnd.oasis.opendocument.presentation"_L1,
                           "application/rtf"_L1, "application/vnd.apple.pages"_L1, "application/vnd.apple.keynote"_L1,
                           "application/x-iwork-pages"_L1, "application/x-iwork-keynote"_L1}))
        || ((types & TextType) && isOf(type, {"text/plain"_L1}));
}

QDateTime SearchMatcher::periodStart(SearchPeriod period, const QDateTime &now)
{
    const QDateTime today = now.date().startOfDay();
    switch (period) {
    case SearchPeriod::Any: return {};
    case SearchPeriod::Today: return today;
    case SearchPeriod::Yesterday: return today.addDays(-1);
    case SearchPeriod::PastWeek: return today.addDays(-7);
    case SearchPeriod::PastMonth: return today.addMonths(-1);
    case SearchPeriod::PastYear: return today.addYears(-1);
    }
    return {};
}

} // namespace core
