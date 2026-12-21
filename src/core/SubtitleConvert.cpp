#include "SubtitleConvert.h"

#include <QRegularExpression>
#include <QStringList>

namespace sc::subs {

namespace {

QString stamp(QString time) {
    time = time.trimmed();
    time.replace(QLatin1Char('.'), QLatin1Char(','));
    // ASS uses H:MM:SS.cc
    static const QRegularExpression ass(QStringLiteral(R"(^(\d+):(\d{2}):(\d{2})[,.](\d{1,3})$)"));
    const auto m = ass.match(time);
    if (!m.hasMatch())
        return {};
    auto frac = m.captured(4);
    while (frac.size() < 3)
        frac.append(QLatin1Char('0'));
    return QStringLiteral("%1:%2:%3,%4")
        .arg(m.captured(1).toInt(), 2, 10, QLatin1Char('0'))
        .arg(m.captured(2), m.captured(3), frac.left(3));
}

QString stripAss(QString text) {
    text.replace(QLatin1String("\\N"), QLatin1String("\n"));
    text.replace(QLatin1String("\\n"), QLatin1String("\n"));
    static const QRegularExpression tags(QStringLiteral(R"(\{[^}]*\})"));
    text.remove(tags);
    return text.trimmed();
}

QByteArray vttOrSrt(const QString &text) {
    QStringList out;
    int index = 1;
    const auto lines = text.split(QLatin1Char('\n'));
    for (int i = 0; i < lines.size(); ++i) {
        const auto line = lines[i].trimmed();
        const int arrow = line.indexOf(QLatin1String("-->"));
        if (arrow < 0)
            continue;
        const auto start = stamp(line.left(arrow));
        const auto end = stamp(line.mid(arrow + 3).trimmed().section(QLatin1Char(' '), 0, 0));
        if (start.isEmpty() || end.isEmpty())
            continue;
        QStringList cue;
        for (int j = i + 1; j < lines.size(); ++j) {
            const auto next = lines[j].trimmed();
            if (next.isEmpty())
                break;
            if (next.contains(QLatin1String("-->")))
                break;
            cue.append(next);
        }
        if (cue.isEmpty())
            continue;
        out << QString::number(index++) << start + QStringLiteral(" --> ") + end << cue.join(QLatin1Char('\n')) << QString();
    }
    return out.join(QLatin1Char('\n')).toUtf8();
}

QByteArray assToSrt(const QString &text) {
    QStringList out;
    int index = 1;
    int startField = 1, endField = 2, textField = 9, fields = 10;
    for (const auto &raw : text.split(QLatin1Char('\n'))) {
        const auto line = raw.trimmed();
        if (line.startsWith(QLatin1String("Format:"), Qt::CaseInsensitive)) {
            const auto names = line.mid(7).split(QLatin1Char(','));
            fields = names.size();
            for (int i = 0; i < names.size(); ++i) {
                const auto name = names[i].trimmed().toLower();
                if (name == QLatin1String("start"))
                    startField = i;
                else if (name == QLatin1String("end"))
                    endField = i;
                else if (name == QLatin1String("text"))
                    textField = i;
            }
            continue;
        }
        if (!line.startsWith(QLatin1String("Dialogue:"), Qt::CaseInsensitive))
            continue;
        const auto parts = line.mid(9).split(QLatin1Char(','));
        if (parts.size() < fields)
            continue;
        const auto start = stamp(parts[startField]);
        const auto end = stamp(parts[endField]);
        QString cue = parts.mid(textField).join(QLatin1Char(','));
        cue = stripAss(cue);
        if (start.isEmpty() || end.isEmpty() || cue.isEmpty())
            continue;
        out << QString::number(index++) << start + QStringLiteral(" --> ") + end << cue << QString();
    }
    return out.join(QLatin1Char('\n')).toUtf8();
}

} // namespace

bool rokuNative(const QString &url) {
    const auto path = url.toLower();
    return path.contains(QLatin1String(".srt")) || path.contains(QLatin1String(".ttml")) || path.contains(QLatin1String(".dfxp"));
}

bool needsSrt(const QString &url, const QByteArray &body) {
    const auto path = url.toLower();
    if (path.contains(QLatin1String(".vtt")) || path.contains(QLatin1String(".ass")) || path.contains(QLatin1String(".ssa")))
        return true;
    if (body.startsWith("WEBVTT") || body.contains("[Script Info]") || body.contains("[Events]"))
        return true;
    return false;
}

QByteArray toSrt(const QByteArray &body) {
    auto text = QString::fromUtf8(body);
    text.remove(QChar(0xFEFF));
    if (text.contains(QLatin1String("[Events]")) || text.contains(QLatin1String("Dialogue:")))
        return assToSrt(text);
    return vttOrSrt(text);
}

} // namespace sc::subs
