import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Window {
    id: panel
    title: "Viewing history"
    flags: Qt.Dialog | Qt.WindowTitleHint | Qt.WindowCloseButtonHint
    modality: Qt.WindowModal
    width: 480; height: 428
    minimumWidth: 320; minimumHeight: 200
    color: "#202224"
    palette.window: color
    palette.windowText: "#f1efeb"
    palette.text: "#f1efeb"
    palette.button: "#373a3c"
    palette.buttonText: "#f1efeb"
    palette.base: "#202224"
    palette.highlight: "#6e5940"
    palette.highlightedText: "#ffffff"

    ListModel { id: files }
    function present() {
        files.clear()
        for (const entry of historyStore.entries()) files.append(entry)
        show(); raise(); requestActivate()
    }

    ColumnLayout {
        anchors.fill: parent; spacing: 0
        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 12
            Button {
                text: "Open all"; enabled: files.count > 0
                onClicked: { panel.close(); media.openAllHistory() }
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "Delete all…"; flat: true; enabled: files.count > 0
                onClicked: confirmClear.open()
            }
        }
        Rectangle { Layout.fillWidth: true; height: 1; color: "#3a3c3e" }
        ListView {
            id: list
            Layout.fillHeight: true; Layout.fillWidth: true
            clip: true; model: files
            section.property: "day"
            section.delegate: Label {
                required property string section
                width: list.width
                text: section; font.weight: Font.DemiBold; font.pixelSize: 12
                leftPadding: 16; topPadding: 12; bottomPadding: 6
                color: "#d6bd9b"
            }
            delegate: RowLayout {
                id: row
                required property int index
                required property string name
                required property string folder
                required property string path
                required property string preview
                required property string extension
                required property string time
                width: list.width - 12
                spacing: 0
                ItemDelegate {
                    Layout.fillWidth: true; Layout.preferredHeight: 54
                    leftPadding: 16
                    Accessible.name: row.name + ", " + row.folder
                    onClicked: { panel.close(); media.openFromHistory(row.path) }
                    contentItem: RowLayout {
                        spacing: 10
                        Rectangle {
                            Layout.preferredWidth: 56; Layout.preferredHeight: 40
                            radius: 2; color: "#181a1b"; clip: true
                            Image {
                                id: thumb
                                anchors.fill: parent; source: row.preview; asynchronous: true
                                cache: false; fillMode: Image.PreserveAspectFit
                            }
                            Label {
                                anchors.centerIn: parent; visible: thumb.status === Image.Error
                                text: row.extension; color: "#b7b6b3"; font.pixelSize: 10
                            }
                        }
                        ColumnLayout {
                            spacing: 2; Layout.fillWidth: true
                            Label { text: row.name; elide: Text.ElideMiddle; Layout.fillWidth: true }
                            Label {
                                text: row.folder; font.pixelSize: 11; color: "#b7b6b3"
                                elide: Text.ElideMiddle; Layout.fillWidth: true
                            }
                        }
                        Label { text: row.time; font.pixelSize: 11; color: "#b7b6b3" }
                    }
                }
                ToolButton {
                    text: "×"; font.pixelSize: 18; Layout.preferredWidth: 32
                    Accessible.name: "Remove " + row.name + " from history"
                    ToolTip.visible: hovered; ToolTip.text: "Remove from history"
                    onClicked: { if (historyStore.remove(row.path)) files.remove(row.index) }
                }
            }
            ScrollBar.vertical: ScrollBar {}
            Label { anchors.centerIn: parent; visible: files.count === 0; text: "No viewing history" }
        }
    }
    Dialog {
        id: confirmClear
        anchors.centerIn: parent; modal: true
        title: "Delete all viewing history?"
        standardButtons: Dialog.Cancel | Dialog.Yes
        onAccepted: { if (historyStore.clear()) files.clear() }
    }
    Shortcut { sequence: "Esc"; enabled: !confirmClear.visible; onActivated: panel.close() }
}
