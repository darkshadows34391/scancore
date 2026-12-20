#pragma once

#include <QByteArray>
#include <QString>

namespace sc::subs {

// True for subtitle files Media Assistant can take as-is.
bool rokuNative(const QString &url);
// True when the body or name is WebVTT, ASS/SSA, or an HLS subtitle playlist.
bool needsSrt(const QString &url, const QByteArray &body = {});
// WebVTT, ASS/SSA or SRT as SubRip. Empty when nothing readable is in `body`.
QByteArray toSrt(const QByteArray &body);

} // namespace sc::subs
