import QtQuick
import QtQuick.Controls.Basic
Menu {
    id: menu
    required property string type
    popupType: Popup.Window
    MenuItem { text: "Off"; onTriggered: player.selectTrack(menu.type,-1) }
    Instantiator {
        model: player.tracks.filter(function(t) { return t.type===menu.type })
        delegate: MenuItem {
            required property var modelData
            text: modelData.label; checkable: true; checked: modelData.selected
            onTriggered: player.selectTrack(menu.type,modelData.id)
        }
        onObjectAdded: (i,o) => menu.insertItem(i+1,o)
        onObjectRemoved: (i,o) => menu.removeItem(o)
    }
}
