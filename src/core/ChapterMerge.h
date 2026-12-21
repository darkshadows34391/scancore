#pragma once

#include <QString>
#include <QVariantList>
#include <QVariantMap>

namespace sc::chapters {

// Chapter number used to line lists up: "12", "12.5", or the number in the title.
QString numberKey(const QVariantMap &chapter);
bool englishLanguage(const QString &language);
// lists: [{source, chapters: [...]}]. One row per chapter number, gaps filled
// from whichever list has that chapter. Each row keeps alternates.
QVariantList merge(const QVariantList &lists);
// Next alternate after `url`, or empty.
QVariantMap nextAlternate(const QVariantMap &chapter, const QString &url);

} // namespace sc::chapters
