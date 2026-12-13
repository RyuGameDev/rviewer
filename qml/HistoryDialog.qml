pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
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
    function reload() {
        files.clear()
        for (const entry of historyStore.entries()) files.append(entry)
    }
    function present() {
        reload()
        show(); raise(); requestActivate()
    }

    component DayAction: ToolButton {
        implicitWidth: 32; implicitHeight: 32
        display: AbstractButton.IconOnly
        icon.width: 17; icon.height: 17
        Accessible.name: text
        hoverEnabled: true
        ToolTip.visible: hovered && !pressed
        ToolTip.delay: 400
        ToolTip.text: text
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
                onClicked: confirmClear.ask("")
            }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: "#3a3c3e" }
        ListView {
            id: list
            Layout.fillHeight: true; Layout.fillWidth: true
            clip: true; model: files
            section.property: "day"
            section.delegate: RowLayout {
                id: header
                required property string section
                readonly property string dateLabel: historyStore.dayLabel(section)
                width: list.width - 12; height: 40; spacing: 2
                Label {
                    Layout.fillWidth: true; Layout.leftMargin: 16
                    text: header.dateLabel; elide: Text.ElideRight
                    font.weight: Font.DemiBold; font.pixelSize: 12; color: "#d6bd9b"
                }
                DayAction {
                    objectName: "openDay-" + header.section
                    text: "Open all from " + header.dateLabel
                    icon.source: "qrc:/assets/icons/open-all.svg"
                    icon.color: "#e4be89"
                    onClicked: { panel.close(); media.openAllHistory(header.section) }
                }
                DayAction {
                    objectName: "deleteDay-" + header.section
                    text: "Delete history for " + header.dateLabel
                    icon.source: "qrc:/assets/icons/trash.svg"
                    icon.color: "#efa99d"
                    onClicked: confirmClear.ask(header.section)
                }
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
            Column {
                anchors.centerIn: parent; visible: files.count === 0; spacing: 6
                width: parent.width - 32
                Label { anchors.horizontalCenter: parent.horizontalCenter; text: "No viewing history" }
                Label {
                    width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
                    text: "When you close a window, its last photo or video appears here."
                    font.pixelSize: 12; color: "#b7b6b3"
                }
            }
        }
    }
    Dialog {
        id: confirmClear; objectName: "confirmClear"
        property string day
        function ask(dateKey) {
            day = dateKey
            open()
        }
        anchors.centerIn: parent; modal: true
        width: Math.min(340, panel.width - 24)
        title: day ? "Delete history for this date?" : "Delete all viewing history?"
        Label {
            width: confirmClear.availableWidth; wrapMode: Text.WordWrap
            text: (confirmClear.day ? historyStore.dayLabel(confirmClear.day) + "\n\n" : "")
                + "Your media files will stay on disk."
        }
        footer: DialogButtonBox {
            Button {
                objectName: "deleteHistory"
                text: "Delete history"; palette.buttonText: "#efa99d"
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
            Button {
                objectName: "cancelDelete"
                text: "Cancel"
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
        }
        onAccepted: {
            if (day) {
                if (historyStore.clearDay(day)) panel.reload()
            } else if (historyStore.clear()) files.clear()
        }
    }
    Shortcut { sequence: "Esc"; enabled: !confirmClear.visible; onActivated: panel.close() }
}
