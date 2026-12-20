#pragma once

#include <QByteArray>
#include <QHostAddress>
#include <QString>
#include <QUrl>
#include <QVariantMap>

namespace sc::roku {

constexpr int kEcpPort = 8060;
inline const QString kPlayOnRokuId = QStringLiteral("15985");

// One SSDP reply: ST, LOCATION and USN, header names matched without case.
struct SsdpHit {
    QString st;
    QUrl location;
    QString usn;
};

SsdpHit parseSsdp(const QByteArray &datagram);
bool isRokuHit(const SsdpHit &hit);

// /query/device-info: name, model, serial. Empty when the body is not a Roku.
QVariantMap parseDeviceInfo(const QByteArray &xml);

// /query/media-player: state (play, pause, buffer, …), position and duration
// in seconds. Empty when the body is not a player document.
QVariantMap parseMediaPlayer(const QByteArray &xml);

QString videoFormat(bool hls, const QUrl &url);
QUrl playOnRokuUrl(const QHostAddress &host, int port, const QString &mediaUrl, const QString &title, const QString &format);
QUrl ecpUrl(const QHostAddress &host, int port, const QString &pathAndQuery);

// A VOD media playlist that starts at `startAt` seconds, so a Roku (which
// cannot seek Play on Roku) begins near the phone's position. Master
// playlists and a start of 0 are returned unchanged.
QByteArray playlistFrom(const QByteArray &playlist, double startAt);

QString limitedControlMessage();

} // namespace sc::roku
