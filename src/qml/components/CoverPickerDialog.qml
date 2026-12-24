import QtQuick
import QtQuick.Controls.Basic
import Scancore

// Covers of this title from the matched sources. Picking one only changes
// the picture shown here and in the library; chapters still come from the
// series' own source.
Dialog {
    id: dialog
    property var series: ({})
    property string media: "comic"
    property string seriesId: ""
    property var task: null
    readonly property var covers: task && task.ok ? task.result : []

    function start(shownSeries, id, kind) {
        series = shownSeries || {}
        seriesId = id
        media = kind || "comic"
        const payload = {
            title: series.originalTitle || series.title || "",
            source: series.source || "",
            sourceLabel: series.sourceLabel || "",
            sourceUrl: series.sourceUrl || "",
            cover: series.originalCover || series.cover || ""
        }
        task = media === "novel" ? Novels.sourceCovers(payload) : Comics.sourceCovers(payload)
        open()
    }
    function apply(url, referer) {
        const own = Object.assign({}, Library.edits(seriesId))
        if (url) {
            own.cover = url
            if (referer)
                own.coverReferer = referer
            else
                delete own.coverReferer
        } else {
            delete own.cover
            delete own.coverReferer
        }
        Library.setEdits(seriesId, own)
        Library.clearCoverFile(seriesId)
        close()
    }

    parent: Overlay.overlay
    x: Math.round(((parent ? parent.width : 0) - width) / 2)
    y: Math.round(((parent ? parent.height : 0) - height) / 2)
    width: Math.min(520, (parent ? parent.width : 520) - 32)
    height: Math.min(560, (parent ? parent.height : 560) - 48)
    modal: true
    focus: true
    padding: 20
    Overlay.modal: Rectangle { color: Theme.overlay }
    background: SurfacePanel {
        radius: Theme.radiusXl
        fill: Theme.surface
        border.width: 1
        border.color: Theme.borderStrong
    }

    contentItem: Column {
        spacing: 12
        Text {
            width: parent.width
            text: qsTr("Change cover")
            color: Theme.text
            font.family: Theme.fontSans
            font.pixelSize: Theme.textLg
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: qsTr("Pick a cover from another source. Chapters stay on this series' source.")
            color: Theme.textMuted
            font.family: Theme.fontSans
            font.pixelSize: Theme.textSm
        }
        Text {
            visible: dialog.task && dialog.task.loading
            text: qsTr("Looking for covers…")
            color: Theme.textMuted
            font.family: Theme.fontSans
            font.pixelSize: Theme.textSm
        }
        GridView {
            id: grid
            width: parent.width
            height: Math.max(180, dialog.height - 180)
            cellWidth: 120
            cellHeight: 190
            clip: true
            model: dialog.covers
            delegate: Item {
                required property var modelData
                width: grid.cellWidth
                height: grid.cellHeight
                Column {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 6
                    Cover {
                        width: 96
                        height: 144
                        radius: Theme.radiusMd
                        source: modelData.cover
                        referer: modelData.referer || ""
                        title: modelData.label || ""
                    }
                    Text {
                        width: 108
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideRight
                        text: modelData.label || modelData.source || ""
                        color: Theme.textMuted
                        font.family: Theme.fontSans
                        font.pixelSize: Theme.textXs
                    }
                }
                TapHandler { onTapped: dialog.apply(modelData.cover, modelData.referer || "") }
            }
        }
        DialogActions {
            ScButton {
                text: qsTr("Reset to default")
                variant: "ghost"
                onClicked: dialog.apply("", "")
            }
            ScButton { text: qsTr("Cancel"); variant: "ghost"; onClicked: dialog.close() }
        }
    }
}
