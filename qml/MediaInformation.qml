import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
Window {
    id: info
    title: "Media information"; flags: Qt.Dialog | Qt.WindowTitleHint | Qt.WindowCloseButtonHint
    modality: Qt.WindowModal; width: 390; height: 270; color: "#202224"
    function present() { show(); raise(); requestActivate() }
    ColumnLayout {
        anchors.fill: parent; anchors.margins: 18; spacing: 8
        Label { text: media.name; font.bold: true; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true }
        Label { text: media.pixels.width>0 ? media.pixels.width+" × "+media.pixels.height+" display pixels" : "Dimensions unavailable" }
        Label { visible: media.kind==="image"; text: "Viewing rotation  "+media.angle+"°" }
        Label { visible: media.kind==="video"; text: player.codec || "Video codec unavailable"; wrapMode: Text.Wrap; Layout.fillWidth: true }
        Label { visible: media.kind==="video"; text: "Hardware decoder  "+(player.decoder && player.decoder!=="no" ? player.decoder : "None reported") }
        Label { text: media.path; wrapMode: Text.WrapAnywhere; Layout.fillWidth: true; maximumLineCount: 4; elide: Text.ElideMiddle; color: "#b7b6b3" }
        Item { Layout.fillHeight: true }
        RowLayout {
            Layout.fillWidth: true
            Button { text: "Copy path"; onClicked: media.copyPath() }
            Item { Layout.fillWidth: true }
            Button { text: "Done"; onClicked: info.close() }
        }
    }
    Shortcut { sequence: "Esc"; onActivated: info.close() }
}
