#include "FolderSort.h"

#include <QCollator>
#include <QDateTime>

#include <algorithm>
#include <numeric>

namespace core {

void sortEntries(QList<FolderEntry> &entries, SortKey key, bool descending)
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    // Negative when `a` sorts first, by the chosen key alone.
    const auto byKey = [key](const FolderEntry &a, const FolderEntry &b) -> int {
        switch (key) {
        case SortKey::Size: {
            // Folders compare equal among themselves; packages count as the smallest files.
            const qint64 first = a.info.isDir() ? -1 : a.info.size();
            const qint64 second = b.info.isDir() ? -1 : b.info.size();
            return first == second ? 0 : (first < second ? -1 : 1);
        }
        case SortKey::Modified: {
            const qint64 first = a.info.lastModified().toMSecsSinceEpoch();
            const qint64 second = b.info.lastModified().toMSecsSinceEpoch();
            return first == second ? 0 : (first < second ? -1 : 1);
        }
        case SortKey::Type: // compared by sort keys below
        case SortKey::Name:
            break;
        }
        return 0;
    };

    // Collating a pair of strings is slow, and a sort compares each name many
    // times; sort keys are made once per name and compare like the collator.
    QList<QCollatorSortKey> names;
    QList<QCollatorSortKey> types;
    names.reserve(entries.size());
    for (const FolderEntry &entry : std::as_const(entries)) {
        names.append(collator.sortKey(entry.info.fileName()));
        if (key == SortKey::Type)
            types.append(collator.sortKey(entry.typeName));
    }
    QList<qsizetype> order(entries.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](qsizetype i, qsizetype j) {
        const FolderEntry &a = entries.at(i);
        const FolderEntry &b = entries.at(j);
        const bool aFolder = a.info.isDir() && !a.package;
        if (aFolder != (b.info.isDir() && !b.package))
            return aFolder;
        int result = key == SortKey::Type ? types.at(i).compare(types.at(j)) : byKey(a, b);
        if (result == 0)
            result = names.at(i).compare(names.at(j));
        return descending ? result > 0 : result < 0;
    });
    QList<FolderEntry> sorted;
    sorted.reserve(entries.size());
    for (const qsizetype index : std::as_const(order))
        sorted.append(std::move(entries[index]));
    entries = std::move(sorted);
}

} // namespace core
