#include "SubtitleConvert.h"

#include <QFileInfo>
#include <QRegularExpression>
#include <QStringDecoder>
#include <QStringList>

#include <algorithm>
#include <cmath>

namespace sc::subs {

namespace {

QString decode(const QByteArray &body) {
    QByteArray raw = body;
    if (raw.startsWith("\xEF\xBB\xBF"))
        raw = raw.mid(3);
    QStringDecoder utf8(QStringDecoder::Utf8);
    const QString text = utf8(raw);
    if (utf8.hasError())
        return QString::fromLatin1(raw);
    return text;
}

QString stamp(QString time) {
    time = time.trimmed();
    time.replace(QLatin1Char('.'), QLatin1Char(','));
    // Drop VTT cue settings that sit on the timestamp token.
    time = time.section(QLatin1Char(' '), 0, 0);
    // WebVTT allows MM:SS.mmm; ASS and SRT use H:MM:SS.
    static const QRegularExpression full(QStringLiteral(R"(^(?:(\d+):)?(\d{1,2}):(\d{2})[,.](\d{1,3})$)"));
    const auto m = full.match(time);
    if (!m.hasMatch())
        return {};
    const int hours = m.captured(1).isEmpty() ? 0 : m.captured(1).toInt();
    auto frac = m.captured(4);
    while (frac.size() < 3)
        frac.append(QLatin1Char('0'));
    return QStringLiteral("%1:%2:%3,%4")
        .arg(hours, 2, 10, QLatin1Char('0'))
        .arg(m.captured(2).toInt(), 2, 10, QLatin1Char('0'))
        .arg(m.captured(3), frac.left(3));
}

double stampSeconds(const QString &stampText) {
    const auto parts = stampText.split(QLatin1Char(':'));
    if (parts.size() != 3)
        return -1;
    const auto frac = parts[2].split(QLatin1Char(','));
    return parts[0].toInt() * 3600 + parts[1].toInt() * 60 + frac.value(0).toInt() + frac.value(1).toInt() / 1000.0;
}

QString formatStamp(double seconds) {
    seconds = std::max(0.0, seconds);
    const int ms = int(std::lround(seconds * 1000.0));
    const int h = ms / 3600000;
    const int m = (ms / 60000) % 60;
    const int s = (ms / 1000) % 60;
    const int f = ms % 1000;
    return QStringLiteral("%1:%2:%3,%4")
        .arg(h, 2, 10, QLatin1Char('0'))
        .arg(m, 2, 10, QLatin1Char('0'))
        .arg(s, 2, 10, QLatin1Char('0'))
        .arg(f, 3, 10, QLatin1Char('0'));
}

QString stripMarkup(QString text) {
    text.replace(QLatin1String("\\N"), QLatin1String("\n"));
    text.replace(QLatin1String("\\n"), QLatin1String("\n"));
    text.replace(QLatin1String("\\h"), QLatin1String(" "));
    static const QRegularExpression tags(QStringLiteral(R"(\{[^}]*\})"));
    text.remove(tags);
    static const QRegularExpression html(QStringLiteral(R"(</?[^>]+>)"));
    text.remove(html);
    return text.trimmed();
}

QByteArray finish(const QStringList &cues) {
    if (cues.isEmpty())
        return {};
    return cues.join(QLatin1Char('\n')).toUtf8();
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
            const auto cleaned = stripMarkup(next);
            if (!cleaned.isEmpty())
                cue.append(cleaned);
        }
        if (cue.isEmpty())
            continue;
        out << QString::number(index++) << start + QStringLiteral(" --> ") + end << cue.join(QLatin1Char('\n')) << QString();
    }
    return finish(out);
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
        cue = stripMarkup(cue);
        if (start.isEmpty() || end.isEmpty() || cue.isEmpty())
            continue;
        out << QString::number(index++) << start + QStringLiteral(" --> ") + end << cue << QString();
    }
    return finish(out);
}

int languageFit(const QString &choice, const QString &lang, const QString &name) {
    if (choice.compare(QLatin1String("off"), Qt::CaseInsensitive) == 0)
        return 0;
    const auto needle = choice.toLower();
    const auto a = lang.toLower();
    const auto b = name.toLower();
    if (!needle.isEmpty()) {
        if (!a.isEmpty() && (a == needle || a.contains(needle) || needle.contains(a)))
            return 3;
        if (!b.isEmpty() && (b == needle || b.contains(needle) || needle.contains(b)))
            return 3;
    }
    if (a.startsWith(QLatin1String("en")) || a.contains(QLatin1String("english")) || b.contains(QLatin1String("english")))
        return 2;
    return 1;
}

} // namespace

bool rokuNative(const QString &url) {
    const auto path = QUrl(url).path().toLower();
    return path.endsWith(QLatin1String(".srt")) || path.endsWith(QLatin1String(".ttml")) || path.endsWith(QLatin1String(".dfxp"));
}

bool needsSrt(const QString &url, const QByteArray &body) {
    const auto path = url.toLower();
    if (path.contains(QLatin1String(".vtt")) || path.contains(QLatin1String(".ass")) || path.contains(QLatin1String(".ssa")))
        return true;
    if (body.startsWith("WEBVTT") || body.contains("[Script Info]") || body.contains("[Events]"))
        return true;
    if (body.contains("-->") && (body.contains('.') || body.startsWith("#EXTM3U")))
        return true;
    return false;
}

QByteArray toSrt(const QByteArray &body) {
    auto text = decode(body);
    text.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    text.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    if (text.contains(QLatin1String("[Events]")) || text.contains(QLatin1String("Dialogue:")))
        return assToSrt(text);
    return vttOrSrt(text);
}

QByteArray shiftSrt(const QByteArray &srt, double seconds) {
    if (qAbs(seconds) < 0.001)
        return srt;
    QStringList out;
    int index = 1;
    const auto blocks = QString::fromUtf8(srt).split(QRegularExpression(QStringLiteral("\n\\s*\n")), Qt::SkipEmptyParts);
    for (const auto &block : blocks) {
        const auto lines = block.split(QLatin1Char('\n'));
        int arrowAt = -1;
        for (int i = 0; i < lines.size(); ++i)
            if (lines[i].contains(QLatin1String("-->"))) {
                arrowAt = i;
                break;
            }
        if (arrowAt < 0)
            continue;
        const auto line = lines[arrowAt];
        const int arrow = line.indexOf(QLatin1String("-->"));
        const auto start = stamp(line.left(arrow));
        const auto end = stamp(line.mid(arrow + 3));
        if (start.isEmpty() || end.isEmpty())
            continue;
        double from = stampSeconds(start) - seconds;
        double to = stampSeconds(end) - seconds;
        if (to <= 0.04)
            continue;
        if (from < 0)
            from = 0;
        QStringList cue;
        for (int i = arrowAt + 1; i < lines.size(); ++i)
            if (!lines[i].trimmed().isEmpty())
                cue.append(lines[i]);
        if (cue.isEmpty())
            continue;
        out << QString::number(index++) << formatStamp(from) + QStringLiteral(" --> ") + formatStamp(to) << cue.join(QLatin1Char('\n'))
            << QString();
    }
    return finish(out);
}

QUrl resolveUrl(const QUrl &video, const QString &track) {
    const auto trimmed = track.trimmed();
    if (trimmed.isEmpty())
        return {};
    QUrl url(trimmed);
    if (url.isLocalFile() || url.scheme() == QLatin1String("http") || url.scheme() == QLatin1String("https") ||
        url.scheme() == QLatin1String("file"))
        return url;
    if (QFileInfo(trimmed).isAbsolute() && QFileInfo::exists(trimmed))
        return QUrl::fromLocalFile(trimmed);
    if (video.isValid())
        return video.resolved(QUrl(trimmed));
    return url;
}

QList<Track> hlsTracks(const QByteArray &playlist, const QUrl &base) {
    QList<Track> out;
    static const QRegularExpression uri(QStringLiteral(R"re(URI="([^"]*)")re"));
    static const QRegularExpression lang(QStringLiteral(R"re(LANGUAGE="([^"]*)")re"));
    static const QRegularExpression name(QStringLiteral(R"re(NAME="([^"]*)")re"));
    for (auto line : QString::fromUtf8(playlist).split(QLatin1Char('\n'))) {
        line = line.trimmed();
        if (!line.startsWith(QLatin1String("#EXT-X-MEDIA:")))
            continue;
        if (!line.contains(QLatin1String("TYPE=SUBTITLES")))
            continue;
        const auto uriMatch = uri.match(line);
        if (!uriMatch.hasMatch())
            continue;
        Track track;
        track.url = base.resolved(QUrl(uriMatch.captured(1))).toString(QUrl::FullyEncoded);
        track.lang = lang.match(line).captured(1);
        track.name = name.match(line).captured(1);
        if (track.lang.isEmpty())
            track.lang = track.name;
        out.append(track);
    }
    return out;
}

int pickTrack(const QVariantList &tracks, const QString &choice, const QString &selectedUrl) {
    if (choice.compare(QLatin1String("off"), Qt::CaseInsensitive) == 0)
        return -1;
    if (tracks.isEmpty())
        return -1;
    if (!selectedUrl.isEmpty()) {
        const auto wanted = QUrl(selectedUrl).toString(QUrl::FullyEncoded);
        for (int i = 0; i < tracks.size(); ++i) {
            const auto url = tracks[i].toMap().value(QStringLiteral("url")).toString();
            if (url == selectedUrl || QUrl(url).toString(QUrl::FullyEncoded) == wanted || url.endsWith(selectedUrl) ||
                selectedUrl.endsWith(url))
                return i;
        }
    }
    int picked = 0, best = 0;
    for (int i = 0; i < tracks.size(); ++i) {
        const auto track = tracks[i].toMap();
        const int fit = languageFit(choice, track.value(QStringLiteral("lang")).toString(),
                                    track.value(QStringLiteral("name")).toString() + track.value(QStringLiteral("label")).toString());
        if (fit > best) {
            best = fit;
            picked = i;
        }
    }
    return picked;
}

} // namespace sc::subs
