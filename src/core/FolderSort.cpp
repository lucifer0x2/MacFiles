#include "FolderSort.h"

#include <QCollator>
#include <QDateTime>

#include <algorithm>

namespace core {

void sortEntries(QList<FolderEntry> &entries, SortKey key, bool descending)
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    // Negative when `a` sorts first, by the chosen key alone.
    const auto byKey = [key, &collator](const FolderEntry &a, const FolderEntry &b) -> int {
        switch (key) {
        case SortKey::Size:
            if (a.info.isDir() || a.info.size() == b.info.size())
                return 0;
            return a.info.size() < b.info.size() ? -1 : 1;
        case SortKey::Modified: {
            const qint64 first = a.info.lastModified().toMSecsSinceEpoch();
            const qint64 second = b.info.lastModified().toMSecsSinceEpoch();
            return first == second ? 0 : (first < second ? -1 : 1);
        }
        case SortKey::Type:
            return collator.compare(a.typeName, b.typeName);
        case SortKey::Name:
            break;
        }
        return 0;
    };

    std::stable_sort(entries.begin(), entries.end(),
                     [&](const FolderEntry &a, const FolderEntry &b) {
        if (a.info.isDir() != b.info.isDir())
            return a.info.isDir();
        int order = byKey(a, b);
        if (order == 0)
            order = collator.compare(a.info.fileName(), b.info.fileName());
        return descending ? order > 0 : order < 0;
    });
}

} // namespace core
