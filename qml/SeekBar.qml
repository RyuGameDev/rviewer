import QtQuick
import QtQuick.Controls.Basic
Slider {
    id: bar
    property string hint: ""
    property bool showHint: false
    property real hoverFraction: availableWidth > 0 ? Math.max(0,Math.min(1,(hover.point.position.x-leftPadding)/availableWidth)) : 0
    focusPolicy: Qt.NoFocus
    hoverEnabled: true
    leftPadding: 4; rightPadding: 4
    implicitHeight: 23
    background: Item {
        x: bar.leftPadding; width: bar.availableWidth; height: bar.height
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            height: bar.hovered || bar.pressed ? 4 : 2; width: parent.width; radius: height/2; color: "#66ffffff"
            Rectangle { height: parent.height; width: parent.width * bar.visualPosition; radius: parent.radius; color: "#faf8f4" }
        }
    }
    handle: Rectangle {
        x: bar.leftPadding + bar.visualPosition * (bar.availableWidth-width)
        y: (bar.height-height)/2; width: 8; height: 8; radius: 4; color: "#faf8f4"
        visible: bar.hovered || bar.pressed
    }
    HoverHandler { id: hover; blocking: false }
    ToolTip {
        visible: bar.showHint && hover.hovered
        text: bar.hint
        x: Math.max(0,Math.min(bar.width-width,hover.point.position.x-width/2)); y: -height+2
    }
}
