#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

namespace sc::subs {

// One subtitle track from an HLS master playlist or an extension video.
struct Track {
    QString url;
    QString lang;
    QString name;
};

// True for subtitle files Media Assistant can take as-is.
bool rokuNative(const QString &url);
// True when the body or name is WebVTT, ASS/SSA, or an HLS subtitle playlist.
bool needsSrt(const QString &url, const QByteArray &body = {});
// WebVTT, ASS/SSA or SRT as SubRip. Empty when nothing readable is in `body`.
QByteArray toSrt(const QByteArray &body);
// Shift SubRip cues by `seconds` (negative starts earlier). Cues that end
// at or before 0 are dropped; a cue that starts before 0 is clipped.
QByteArray shiftSrt(const QByteArray &srt, double seconds);
// Absolute subtitle address: `track` as-is when it is already http(s) or a
// local file, otherwise resolved against the video.
QUrl resolveUrl(const QUrl &video, const QString &track);
// TYPE=SUBTITLES renditions in an HLS master playlist, URIs made absolute.
QList<Track> hlsTracks(const QByteArray &playlist, const QUrl &base);
// Index of the track to cast: the player's selected file, else the language
// pick, else English, else the first. -1 when `tracks` is empty or `choice`
// is "off".
int pickTrack(const QVariantList &tracks, const QString &choice, const QString &selectedUrl = {});

} // namespace sc::subs
