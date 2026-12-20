#include "core/AppUpdate.h"

#include <QTest>

using namespace sc;

class AppUpdateTests : public QObject {
    Q_OBJECT

private slots:
    void pointsAtTheFork() {
        QCOMPARE(appupdate::kRepository, QStringLiteral("darkshadows34391/scancore"));
        QCOMPARE(appupdate::latestReleaseUrl().toString(),
                 QStringLiteral("https://api.github.com/repos/darkshadows34391/scancore/releases/latest"));
        QCOMPARE(appupdate::releasesPageUrl(), QStringLiteral("https://github.com/darkshadows34391/scancore/releases"));
        QVERIFY(!appupdate::latestReleaseUrl().toString().contains(QLatin1String("medium-gh")));
    }

    void matchesAndroidArm64Assets() {
        const auto suffix = QStringLiteral("-android-arm64.apk");
        QVERIFY(appupdate::assetMatches(QStringLiteral("android-arm64.apk"), suffix));
        QVERIFY(appupdate::assetMatches(QStringLiteral("SCANCORE-3.6.3-android-arm64.apk"), suffix));
        QVERIFY(!appupdate::assetMatches(QStringLiteral("SCANCORE-3.6.3-android-arm64.apk.sig"), suffix));
        QVERIFY(!appupdate::assetMatches(QStringLiteral("SCANCORE-3.6.3-android-armv7.apk"), suffix));
        QVERIFY(!appupdate::assetMatches(QStringLiteral("SCANCORE-3.6.3-windows-x64-setup.exe"), suffix));
    }

    void comparesReleaseTags() {
        QVERIFY(appupdate::isNewer(QStringLiteral("v3.6.3"), QStringLiteral("3.6.2")));
        QVERIFY(appupdate::isNewer(QStringLiteral("3.6.3"), QStringLiteral("3.6.2")));
        QVERIFY(!appupdate::isNewer(QStringLiteral("v3.6.2"), QStringLiteral("3.6.2")));
        QVERIFY(!appupdate::isNewer(QStringLiteral("v3.6.1"), QStringLiteral("3.6.2")));
    }
};

QTEST_GUILESS_MAIN(AppUpdateTests)
#include "tst_appupdate.moc"
