#pragma once

#include "FolderEntry.h"

#include <QList>

namespace core {

enum class SortKey { Name, Size, Modified, Type };

// Sorts a listing in place. Folders always come before files, and packages
// (applications and alike) sort with the files, as in Finder; packages have
// no size of their own here and sort as the smallest; names compare
// the way a person reads them ("file2" before "file10", case ignored), and
// equal sizes, dates or types fall back to the name.
void sortEntries(QList<FolderEntry> &entries, SortKey key, bool descending);

} // namespace core
