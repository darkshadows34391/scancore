#include "CastRoku.h"

#include <QRegularExpression>
#include <QUrlQuery>
#include <QXmlStreamReader>

namespace sc::roku {

namespace {

QString xmlText(const QByteArray &xml, const QString &tag) {
    QXmlStreamReader reader(xml);
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement() && reader.name() == tag)
            return reader.readElementText().trimmed();
    }
    return {};
}

double millisField(const QString &text) {
    // "6916 ms" or "6916".
    const auto number = text.trimmed().split(QLatin1Char(' ')).value(0);
    bool ok = false;
    const auto ms = number.toDouble(&ok);
    return ok ? ms / 1000.0 : -1;
}

} // namespace

SsdpHit parseSsdp(const QByteArray &datagram) {
    SsdpHit hit;
    for (auto line : datagram.split('\n')) {
        line = line.trimmed();
        const auto colon = line.indexOf(':');
        if (colon <= 0)
            continue;
        const auto name = line.left(colon).trimmed().toLower();
        const auto value = QString::fromUtf8(line.mid(colon + 1).trimmed());
        if (name == QLatin1String("st") || (name == QLatin1String("nt") && hit.st.isEmpty()))
            hit.st = value;
        else if (name == QLatin1String("location"))
            hit.location = QUrl(value);
        else if (name == QLatin1String("usn"))
            hit.usn = value;
    }
    return hit;
}

bool isRokuHit(const SsdpHit &hit) {
    if (hit.st.contains(QLatin1String("roku:ecp"), Qt::CaseInsensitive))
        return true;
    if (hit.usn.contains(QLatin1String("roku:ecp"), Qt::CaseInsensitive))
        return true;
    return hit.location.port() == kEcpPort;
}

QVariantMap parseDeviceInfo(const QByteArray &xml) {
    if (!xml.contains("<device-info") && !xml.contains("<device-info>"))
        return {};
    const auto vendor = xmlText(xml, QStringLiteral("vendor-name"));
    const auto serial = xmlText(xml, QStringLiteral("serial-number"));
    if (vendor.isEmpty() && serial.isEmpty() && xmlText(xml, QStringLiteral("model-name")).isEmpty())
        return {};
    QString name = xmlText(xml, QStringLiteral("user-device-name"));
    if (name.isEmpty())
        name = xmlText(xml, QStringLiteral("friendly-device-name"));
    if (name.isEmpty())
        name = xmlText(xml, QStringLiteral("default-device-name"));
    if (name.isEmpty())
        name = xmlText(xml, QStringLiteral("friendly-model-name"));
    if (name.isEmpty())
        name = xmlText(xml, QStringLiteral("model-name"));
    return {{QStringLiteral("name"), name},
            {QStringLiteral("model"), xmlText(xml, QStringLiteral("friendly-model-name"))},
            {QStringLiteral("serial"), serial},
            {QStringLiteral("vendor"), vendor}};
}

QVariantMap parseMediaPlayer(const QByteArray &xml) {
    if (!xml.contains("<player"))
        return {};
    QXmlStreamReader reader(xml);
    QString state;
    bool error = false;
    double position = -1, duration = -1;
    while (!reader.atEnd()) {
        reader.readNext();
        if (!reader.isStartElement())
            continue;
        if (reader.name() == QLatin1String("player")) {
            const auto attrs = reader.attributes();
            state = attrs.value(QLatin1String("state")).toString();
            error = attrs.value(QLatin1String("error")) == QLatin1String("true");
        } else if (reader.name() == QLatin1String("position")) {
            position = millisField(reader.readElementText());
        } else if (reader.name() == QLatin1String("duration") || reader.name() == QLatin1String("runtime")) {
            const auto value = millisField(reader.readElementText());
            if (value > duration)
                duration = value;
        }
    }
    if (state.isEmpty() && position < 0)
        return {};
    return {{QStringLiteral("state"), state},
            {QStringLiteral("error"), error},
            {QStringLiteral("position"), position},
            {QStringLiteral("duration"), duration}};
}

QString videoFormat(bool hls, const QUrl &url) {
    if (hls)
        return QStringLiteral("hls");
    const auto suffix = url.path().section(QLatin1Char('.'), -1).toLower();
    if (suffix == QLatin1String("mkv"))
        return QStringLiteral("mkv");
    if (suffix == QLatin1String("mpd"))
        return QStringLiteral("dash");
    return QStringLiteral("mp4");
}

QUrl ecpUrl(const QHostAddress &host, int port, const QString &pathAndQuery) {
    QUrl url;
    url.setScheme(QStringLiteral("http"));
    url.setHost(host.toString());
    url.setPort(port > 0 ? port : kEcpPort);
    const auto q = pathAndQuery.indexOf(QLatin1Char('?'));
    if (q < 0) {
        url.setPath(pathAndQuery.startsWith(QLatin1Char('/')) ? pathAndQuery : QLatin1Char('/') + pathAndQuery);
    } else {
        url.setPath(pathAndQuery.left(q));
        url.setQuery(pathAndQuery.mid(q + 1));
    }
    return url;
}

QUrl playOnRokuUrl(const QHostAddress &host, int port, const QString &mediaUrl, const QString &title, const QString &format) {
    QUrl url = ecpUrl(host, port, QStringLiteral("/input/") + kPlayOnRokuId);
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("t"), QStringLiteral("v"));
    query.addQueryItem(QStringLiteral("u"), mediaUrl);
    query.addQueryItem(QStringLiteral("k"), QStringLiteral("(null)"));
    query.addQueryItem(QStringLiteral("videoName"), title.isEmpty() ? QStringLiteral("(null)") : title);
    query.addQueryItem(QStringLiteral("videoFormat"), format);
    url.setQuery(query);
    return url;
}

QByteArray playlistFrom(const QByteArray &playlist, double startAt) {
    if (startAt <= 0.5 || !playlist.startsWith("#EXTM3U"))
        return playlist;
    if (playlist.contains("#EXT-X-STREAM-INF"))
        return playlist;

    const auto lines = QString::fromUtf8(playlist).split(QLatin1Char('\n'));
    QStringList header, kept;
    QString pending;
    double at = 0;
    bool skipping = true;
    static const QRegularExpression extinf(QStringLiteral(R"(#EXTINF:([0-9.]+))"));

    auto flushHeader = [&](const QString &line) {
        if (skipping)
            header.append(line);
        else
            kept.append(line);
    };

    for (auto line : lines) {
        const auto trimmed = line.trimmed();
        if (trimmed.startsWith(QLatin1String("#EXTINF:"))) {
            pending = trimmed;
            continue;
        }
        if (trimmed.isEmpty())
            continue;
        if (trimmed.startsWith(QLatin1Char('#'))) {
            // Tags that belong with the next segment stay with it; the rest
            // are playlist headers (target duration, map, version).
            if (trimmed.startsWith(QLatin1String("#EXT-X-DISCONTINUITY")) || trimmed.startsWith(QLatin1String("#EXT-X-KEY")) ||
                trimmed.startsWith(QLatin1String("#EXT-X-MAP")) || trimmed.startsWith(QLatin1String("#EXT-X-BYTERANGE")) ||
                trimmed.startsWith(QLatin1String("#EXT-X-PROGRAM-DATE-TIME"))) {
                if (!skipping)
                    kept.append(trimmed);
                else if (trimmed.startsWith(QLatin1String("#EXT-X-MAP")) || trimmed.startsWith(QLatin1String("#EXT-X-KEY")))
                    header.append(trimmed);
            } else {
                flushHeader(trimmed);
            }
            continue;
        }
        const auto match = extinf.match(pending);
        const double length = match.hasMatch() ? match.captured(1).toDouble() : 0;
        if (skipping && at + length <= startAt) {
            at += length;
            pending.clear();
            continue;
        }
        skipping = false;
        if (!pending.isEmpty())
            kept.append(pending);
        kept.append(trimmed);
        pending.clear();
        at += length;
    }

    if (kept.isEmpty())
        return playlist;
    QStringList out = header;
    if (!out.contains(QStringLiteral("#EXTM3U")))
        out.prepend(QStringLiteral("#EXTM3U"));
    out += kept;
    if (!playlist.contains("#EXT-X-ENDLIST") || out.contains(QStringLiteral("#EXT-X-ENDLIST")))
        return out.join(QLatin1Char('\n')).toUtf8() + '\n';
    out.append(QStringLiteral("#EXT-X-ENDLIST"));
    return out.join(QLatin1Char('\n')).toUtf8() + '\n';
}

QString limitedControlMessage() {
    return QStringLiteral("On the Roku, set Settings → System → Advanced system settings → Control by mobile apps to Enabled, then try again.");
}

} // namespace sc::roku
