#include "AppUpdate.h"

#include <QVersionNumber>

namespace sc::appupdate {

QUrl latestReleaseUrl() {
    return QUrl(QStringLiteral("https://api.github.com/repos/%1/releases/latest").arg(kRepository));
}

QString releasesPageUrl() {
    return QStringLiteral("https://github.com/%1/releases").arg(kRepository);
}

bool assetMatches(const QString &name, const QString &suffix) {
    if (suffix.isEmpty() || name.endsWith(suffix + QStringLiteral(".sig")))
        return false;
    if (name.endsWith(suffix))
        return true;
    // The Android workflow artifact is android-arm64.apk, without the
    // SCANCORE-<version> prefix the release packages use.
    return suffix.startsWith(QLatin1Char('-')) && name == suffix.mid(1);
}

bool isNewer(const QString &tag, const QString &running) {
    auto version = tag;
    if (version.startsWith(QLatin1Char('v')))
        version.remove(0, 1);
    const auto latest = QVersionNumber::fromString(version);
    qsizetype suffix = 0;
    const auto current = QVersionNumber::fromString(running, &suffix);
    const bool prerelease = suffix < running.size();
    return !latest.isNull() && (latest > current || (latest == current && prerelease));
}

} // namespace sc::appupdate
