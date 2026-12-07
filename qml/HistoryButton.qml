import QtQuick
import QtQuick.Controls.Basic

Button {
    id: button
    property bool compact: false
    text: "History"
    Accessible.name: "Viewing history"
    display: compact ? AbstractButton.IconOnly : AbstractButton.TextBesideIcon
    implicitWidth: compact ? 32 : 104
    implicitHeight: 32
    padding: 4; spacing: 6
    icon.source: "qrc:/assets/icons/history.svg"
    icon.width: 16; icon.height: 16; icon.color: "#f6f4ef"
    palette.buttonText: "#f6f4ef"
    font.weight: Font.DemiBold
    hoverEnabled: true
    ToolTip.visible: compact && hovered
    ToolTip.text: text
    ToolTip.delay: 400
    background: Rectangle {
        radius: 4
        color: button.down ? "#525659" : (button.hovered ? "#434749" : "#303335")
        border.color: button.visualFocus ? "#efc891" : "#777b7e"
        border.width: button.visualFocus ? 2 : 1
    }
}
