#pragma once

#include "FolderEntry.h"
#include "SearchQuery.h"
#include "SearchText.h"

#include <QDateTime>
#include <QMimeType>

#include <optional>

namespace core {

// Decides whether a file is a hit for a query and how relevant it is. Safe to
// use from several threads at once.
class SearchMatcher
{
public:
    SearchMatcher(const SearchQuery &query, const QDateTime &now);

    // The entry for the file at `path` when it is a hit, with its relevance
    // set; nothing otherwise. `depth` is the number of folders between the
    // searched folder and the file: 0 for the folder's own items.
    std::optional<FolderEntry> hit(const QString &path, int depth) const;

    // Upstream's relevance: the sum of proximity (1000 less per level below
    // the searched folder), recency (up to 100 for a file used or modified
    // within a day, for files in subfolders only) and the name's rank times
    // ten. Depth therefore outweighs the rest.
    static int relevance(int depth, const QDateTime &lastUsed, int nameRank, const QDateTime &now);

    // Search hits in their order: the most relevant first, then by path as upstream.
    static bool ranksBefore(const FolderEntry &a, const FolderEntry &b);

    static bool hasType(int types, const QFileInfo &info, const QMimeType &type);
    // The earliest time a file's date may have for `period`; invalid for any time.
    static QDateTime periodStart(SearchPeriod period, const QDateTime &now);

private:
    SearchQuery m_query;
    NameMatcher m_names;
    QDateTime m_now;
    QDateTime m_since;
};

} // namespace core
