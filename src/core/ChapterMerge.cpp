#include "ChapterMerge.h"

#include <QHash>
#include <QRegularExpression>

#include <algorithm>

namespace sc::chapters {

QString numberKey(const QVariantMap &chapter) {
    const auto number = chapter.value(QStringLiteral("number")).toString().trimmed();
    static const QRegularExpression digits(QStringLiteral(R"((\d+(?:\.\d+)?))"));
    if (const auto m = digits.match(number); m.hasMatch())
        return m.captured(1);
    if (const auto m = digits.match(chapter.value(QStringLiteral("title")).toString()); m.hasMatch())
        return m.captured(1);
    return {};
}

bool englishLanguage(const QString &language) {
    const auto lang = language.trimmed().toLower();
    return lang.isEmpty() || lang == QLatin1String("*") || lang == QLatin1String("en") || lang.startsWith(QLatin1String("en-"))
        || lang == QLatin1String("english");
}

QVariantList merge(const QVariantList &lists) {
    QHash<QString, QVariantMap> byNumber;
    QStringList order;
    for (const auto &entry : lists) {
        const auto list = entry.toMap();
        const auto source = list.value(QStringLiteral("source")).toString();
        for (const auto &value : list.value(QStringLiteral("chapters")).toList()) {
            auto chapter = value.toMap();
            const auto key = numberKey(chapter);
            if (key.isEmpty())
                continue;
            QVariantMap alternate{{"url", chapter.value(QStringLiteral("url"))},
                                  {"key", chapter.value(QStringLiteral("key"), chapter.value(QStringLiteral("url")))},
                                  {"source", source},
                                  {"title", chapter.value(QStringLiteral("title"))}};
            if (!byNumber.contains(key)) {
                chapter.insert(QStringLiteral("alternates"), QVariantList{alternate});
                chapter.insert(QStringLiteral("source"), source);
                // The unified row shows the chapter, not the source name.
                byNumber.insert(key, chapter);
                order.append(key);
            } else {
                auto row = byNumber.value(key);
                auto alternates = row.value(QStringLiteral("alternates")).toList();
                alternates.append(alternate);
                row.insert(QStringLiteral("alternates"), alternates);
                byNumber.insert(key, row);
            }
        }
    }
    std::sort(order.begin(), order.end(), [](const QString &a, const QString &b) { return a.toDouble() < b.toDouble(); });
    QVariantList out;
    for (const auto &key : order)
        out.append(byNumber.value(key));
    return out;
}

QVariantMap nextAlternate(const QVariantMap &chapter, const QString &url) {
    const auto alternates = chapter.value(QStringLiteral("alternates")).toList();
    for (int i = 0; i < alternates.size(); ++i) {
        if (alternates[i].toMap().value(QStringLiteral("url")).toString() != url)
            continue;
        if (i + 1 < alternates.size())
            return alternates[i + 1].toMap();
        return {};
    }
    return alternates.isEmpty() ? QVariantMap{} : alternates.first().toMap();
}

} // namespace sc::chapters
