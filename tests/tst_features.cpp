#include "core/ChapterMerge.h"
#include "core/SubtitleConvert.h"

#include <QTest>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

using namespace sc;

class FeatureTests : public QObject {
    Q_OBJECT

private slots:
    void convertsVttAndAssToSrt() {
        const QByteArray vtt = "WEBVTT\n\n00:00:01.000 --> 00:00:02.500\nHello\n";
        const auto srt = subs::toSrt(vtt);
        QVERIFY(srt.contains("00:00:01,000 --> 00:00:02,500"));
        QVERIFY(srt.contains("Hello"));
        QVERIFY(subs::needsSrt(QStringLiteral("http://x/en.vtt")));
        const QByteArray ass = "[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n"
                               "Dialogue: 0,0:00:01.00,0:00:02.00,Default,,0,0,0,,{\\i1}Hi\\Nthere\n";
        const auto fromAss = subs::toSrt(ass);
        QVERIFY(fromAss.contains("00:00:01,000 --> 00:00:02,000"));
        QVERIFY(fromAss.contains("Hi"));
        QVERIFY(fromAss.contains("there"));
        QVERIFY(!fromAss.contains("{\\i1}"));
        QVERIFY(fromAss.contains("1\n"));

        // Short WebVTT times, cue commas, CRLF and markup must still become SRT.
        const QByteArray messy = "WEBVTT\r\n\r\n00:01.000 --> 00:02.500 align:start\r\nHello, <i>there</i>\r\n";
        const auto cleaned = subs::toSrt(messy);
        QVERIFY(cleaned.contains("00:00:01,000 --> 00:00:02,500"));
        QVERIFY(cleaned.contains("Hello, there"));
        QVERIFY(!cleaned.contains("<i>"));
        QVERIFY(subs::needsSrt(QStringLiteral("https://cdn.test/captions"), messy));

        const auto shifted = subs::shiftSrt(cleaned, 1.0);
        QVERIFY(shifted.contains("00:00:00,000 --> 00:00:01,500"));

        QCOMPARE(subs::resolveUrl(QUrl(QStringLiteral("https://cdn.test/ep/index.m3u8")), QStringLiteral("subs/en.vtt")).toString(),
                 QStringLiteral("https://cdn.test/ep/subs/en.vtt"));
        const auto hls = subs::hlsTracks("#EXTM3U\n#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",LANGUAGE=\"en\",URI=\"en.m3u8\"\n"
                                         "#EXT-X-STREAM-INF:BANDWIDTH=1,SUBTITLES=\"subs\"\nmedia.m3u8\n",
                                         QUrl(QStringLiteral("https://cdn.test/ep/master.m3u8")));
        QCOMPARE(hls.size(), 1);
        QCOMPARE(hls[0].url, QStringLiteral("https://cdn.test/ep/en.m3u8"));
        QCOMPARE(hls[0].lang, QStringLiteral("en"));
        const QVariantList tracks{QVariantMap{{"url", "https://cdn.test/es.vtt"}, {"lang", "es"}},
                                  QVariantMap{{"url", "https://cdn.test/en.vtt"}, {"lang", "en"}}};
        QCOMPARE(subs::pickTrack(tracks, QStringLiteral("en")), 1);
        QCOMPARE(subs::pickTrack(tracks, QStringLiteral("off")), -1);
        QCOMPARE(subs::pickTrack(tracks, {}, QStringLiteral("https://cdn.test/es.vtt")), 0);
    }

    void mergesChapterGaps() {
        const QVariantList lists{
            QVariantMap{{"source", "a"},
                        {"chapters", QVariantList{QVariantMap{{"number", "1"}, {"url", "a1"}, {"title", "One"}},
                                                  QVariantMap{{"number", "3"}, {"url", "a3"}, {"title", "Three"}}}}},
            QVariantMap{{"source", "b"},
                        {"chapters", QVariantList{QVariantMap{{"number", "2"}, {"url", "b2"}, {"title", "Two"}},
                                                  QVariantMap{{"number", "3"}, {"url", "b3"}, {"title", "Three b"}}}}}};
        const auto merged = chapters::merge(lists);
        QCOMPARE(merged.size(), 3);
        QCOMPARE(merged[0].toMap().value("number").toString(), QStringLiteral("1"));
        QCOMPARE(merged[1].toMap().value("url").toString(), QStringLiteral("b2"));
        QCOMPARE(merged[2].toMap().value("alternates").toList().size(), 2);
        const auto next = chapters::nextAlternate(merged[2].toMap(), QStringLiteral("a3"));
        QCOMPARE(next.value("url").toString(), QStringLiteral("b3"));
        QVERIFY(chapters::englishLanguage(QStringLiteral("en")));
        QVERIFY(chapters::englishLanguage(QStringLiteral("en-US")));
        QVERIFY(!chapters::englishLanguage(QStringLiteral("ja")));
    }
};

QTEST_GUILESS_MAIN(FeatureTests)
#include "tst_features.moc"
