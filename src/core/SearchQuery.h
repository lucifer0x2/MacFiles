#pragma once

#include <QString>

namespace core {

// File types a search can be narrowed to, as upstream's filter popover offers
// them. Several can be chosen; a file passes when it has any of them.
enum SearchType : int {
    AnyType = 0,
    AudioType = 1 << 0,
    DocumentType = 1 << 1, // text documents and presentations of office suites
    FolderType = 1 << 2,
    ImageType = 1 << 3,
    PdfType = 1 << 4, // also PostScript
    SpreadsheetType = 1 << 5,
    TextType = 1 << 6, // plain text, including source code
    VideoType = 1 << 7,
};

// How far back the chosen date of a file may lie, as upstream's presets.
enum class SearchPeriod : int { Any, Today, Yesterday, PastWeek, PastMonth, PastYear };

// Which date of a file a period applies to.
enum class SearchDateField : int { Used, Modified, Created };

// What the user asked for: the text to find in names, below which folder, and
// the filters. Port of upstream's NautilusQuery without its content search.
struct SearchQuery {
    QString text;
    QString location; // the folder searched, to any depth
    bool showHidden = false;
    int types = AnyType; // SearchType flags
    SearchPeriod period = SearchPeriod::Any;
    SearchDateField dateField = SearchDateField::Modified;

    // Without text and filters there is nothing to search for.
    bool isEmpty() const { return text.trimmed().isEmpty() && types == AnyType && period == SearchPeriod::Any; }
};

} // namespace core
