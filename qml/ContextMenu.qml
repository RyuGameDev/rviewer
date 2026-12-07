import QtQuick
import QtQuick.Controls.Basic
Menu {
    id: menu
    popupType: Popup.Window
    onAboutToShow: {
        for (let i=0;i<count;i++) {
            const entry=itemAt(i)
            if (entry && entry.subMenu===playbackOptions) {
                entry.visible=media.kind==="video"
                entry.height=entry.visible ? entry.implicitHeight : 0
            }
        }
    }
    signal historyRequested()
    signal settingsRequested()
    signal informationRequested()
    MenuItem { text: "Open files…"; onTriggered: media.openFiles() }
    MenuItem { text: "Viewing history…"; onTriggered: menu.historyRequested() }
    Menu {
        title: "Navigate"; enabled: playlist.count>1
        MenuItem { text: "Previous media"; onTriggered: playlist.step(-1) }
        MenuItem { text: "Next media"; onTriggered: playlist.step(1) }
    }
    Menu {
        title: "Rotate"; enabled: media.kind==="image" || media.kind==="video"
        MenuItem { text: "Rotate left"; onTriggered: media.rotate(-1) }
        MenuItem { text: "Rotate right"; onTriggered: media.rotate(1) }
        MenuItem { text: "Reset rotation"; onTriggered: media.rotate(0) }
    }
    Menu {
        title: "Window"
        MenuItem { text: "Fit window to media"; onTriggered: viewer.fit() }
        MenuItem { text: "Original size"; onTriggered: viewer.fit(true) }
        MenuItem { text: "Lock aspect ratio"; checkable: true; checked: prefs.values.lockAspect; onTriggered: prefs.set("lockAspect",!prefs.values.lockAspect) }
        Menu {
            title: "Scaling mode"; enabled: !prefs.values.lockAspect
            MenuItem { text: "Fit"; checkable: true; checked: prefs.values.scaling==="fit"; onTriggered: prefs.set("scaling","fit") }
            MenuItem { text: "Fill"; checkable: true; checked: prefs.values.scaling==="fill"; onTriggered: prefs.set("scaling","fill") }
            MenuItem { text: "Stretch"; checkable: true; checked: prefs.values.scaling==="stretch"; onTriggered: prefs.set("scaling","stretch") }
        }
        MenuItem { text: "Always on top"; checkable: true; checked: prefs.values.onTop; onTriggered: prefs.set("onTop",!prefs.values.onTop) }
        MenuItem { text: "Fullscreen"; checkable: true; checked: viewer.full; onTriggered: viewer.toggleFullscreen() }
        MenuItem { text: "Minimize"; onTriggered: viewer.minimize() }
    }
    Menu {
        id: playbackOptions; title: "Playback"
        MenuItem { text: player.paused ? "Play" : "Pause"; onTriggered: player.togglePause() }
        Menu {
            id: speedMenu; title: "Speed"
            Instantiator {
                model: [0.25,0.5,0.75,1,1.25,1.5,2,3,4]
                delegate: MenuItem {
                    required property real modelData
                    text: modelData+"×"; checkable: true; checked: Math.abs(player.speed-modelData)<0.001
                    onTriggered: player.setSpeed(modelData)
                }
                onObjectAdded: (i,o) => speedMenu.insertItem(i,o)
                onObjectRemoved: (i,o) => speedMenu.removeItem(o)
            }
        }
        TrackMenu { title: "Audio track"; type: "audio" }
        TrackMenu { title: "Subtitles"; type: "sub" }
        MenuItem { text: "Add subtitle file…"; onTriggered: media.openSubtitle() }
    }
    Menu {
        title: "File"; enabled: media.path.length>0
        MenuItem { text: "Media information…"; onTriggered: menu.informationRequested() }
        MenuItem { text: "Open file location"; onTriggered: media.openLocation() }
        MenuItem { text: "Copy file path"; onTriggered: media.copyPath() }
    }
    MenuSeparator {}
    MenuItem { text: "Settings…"; onTriggered: menu.settingsRequested() }
    MenuItem { text: "Close"; onTriggered: viewer.closeViewer() }
}
