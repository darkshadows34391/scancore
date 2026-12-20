#pragma once

#include <QString>
#include <QUrl>

namespace sc::appupdate {

// This build updates only from Nathaniel's fork, never from upstream releases.
inline const QString kRepository = QStringLiteral("darkshadows34391/scancore");

QUrl latestReleaseUrl();
QString releasesPageUrl();
// Android arm64 accepts android-arm64.apk and any name ending in
// -android-arm64.apk, such as SCANCORE-<version>-android-arm64.apk.
bool assetMatches(const QString &name, const QString &suffix);
bool isNewer(const QString &tag, const QString &running);

} // namespace sc::appupdate
