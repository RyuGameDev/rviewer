import QtQuick
import QtQuick.Controls.Basic
Item {
    id: overlay
    property bool menuOpen: false
    property bool awake: true
    property bool dragging: timeline.pressed || volume.pressed
    property bool held: player.paused || !player.loaded || dragging || menuOpen || overControl || compactMenu.opened
    readonly property bool overControl: timeline.hovered || volume.hovered || prevButton.hovered || backButton.hovered
        || historyButton.hovered || playButton.hovered || forwardButton.hovered || nextButton.hovered || moreButton.hovered || muteButton.hovered || fullButton.hovered
    property bool showing: awake || held
    property bool narrow: width < 430
    readonly property bool tiny: width < 188 || height < 112
    property real inset: Math.min(14, width * 0.045)
    signal moreRequested()
    signal historyRequested()
    function reveal() { awake=true; hideTimer.restart() }
    function stamp(seconds) {
        const s=Math.max(0,Math.floor(seconds || 0)), h=Math.floor(s/3600), m=Math.floor(s%3600/60)
        return (h ? h+":"+String(m).padStart(2,"0") : m)+":"+String(s%60).padStart(2,"0")
    }
    onHeldChanged: if (!held) reveal()
    onVisibleChanged: if (visible) reveal()
    Timer { id: hideTimer; interval: prefs.values.hideDelay; onTriggered: overlay.awake=false }
    Item {
        id: strip
        objectName: "transport"
        anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
        height: Math.min(parent.height, overlay.tiny ? 62 : (overlay.narrow ? 104 : 76))
        opacity: overlay.showing ? 1 : 0
        enabled: overlay.showing && overlay.visible
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: 140 } }
        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0; color: "#00000000" }
                GradientStop { position: 0.55; color: "#77000000" }
                GradientStop { position: 1; color: "#ae000000" }
            }
        }
        Item {
            id: interactive
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: overlay.inset; rightMargin: overlay.inset; bottomMargin: Math.min(6,overlay.height*0.025) }
            height: Math.min(parent.height, timeline.height+transport.height+(meta.visible ? meta.height : 0))

            SeekBar {
                id: timeline; objectName: "timeline"
                width: parent.width; height: overlay.height < 44 ? 0 : 20
                visible: height > 0
                from: 0; to: Math.max(0.01,player.duration)
                enabled: player.loaded && player.duration > 0
                Accessible.name: "Playback position"
                showHint: true; hint: overlay.stamp(hoverFraction*to)
                Binding { target: timeline; property: "value"; value: player.position; when: !timeline.pressed; restoreMode: Binding.RestoreNone }
                onPressedChanged: if (!pressed && enabled) player.seek(value,false)
            }
            Item {
                id: transport
                anchors.top: timeline.bottom
                width: parent.width; height: Math.min(32,Math.max(1,strip.height-timeline.height))
                readonly property int extent: Math.max(1,Math.min(height,Math.floor(width / 5)))
                Row {
                    anchors.centerIn: parent
                    IconButton { id: prevButton; objectName: "previousMedia"; glyph: "previous"; description: "Previous media"; extent: transport.extent; enabled: playlist.count>1; onClicked: playlist.step(-1) }
                    IconButton { id: backButton; visible: !overlay.tiny; glyph: "back"; description: "Back 10 seconds"; extent: transport.extent; onClicked: player.seek(-10,true) }
                    IconButton { id: playButton; objectName: "playPause"; glyph: player.paused ? "play" : "pause"; description: player.paused ? "Play" : "Pause"; extent: transport.extent; onClicked: player.togglePause() }
                    IconButton { id: forwardButton; visible: !overlay.tiny; glyph: "forward"; description: "Forward 30 seconds"; extent: transport.extent; onClicked: player.seek(30,true) }
                    IconButton { id: nextButton; objectName: "nextMedia"; glyph: "next"; description: "Next media"; extent: transport.extent; enabled: playlist.count>1; onClicked: playlist.step(1) }
                }
                IconButton {
                    id: historyButton; objectName: "transportHistory"
                    visible: overlay.tiny
                    anchors.left: parent.left; anchors.verticalCenter: parent.verticalCenter
                    glyph: "history"; description: "Viewing history"; extent: transport.extent
                    onClicked: overlay.historyRequested()
                }
                IconButton {
                    id: moreButton; visible: overlay.tiny
                    anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                    glyph: "more"; description: "Playback controls"; extent: transport.extent
                    onClicked: compactMenu.popup()
                }
                Text {
                    visible: !overlay.narrow
                    anchors.left: parent.left; anchors.verticalCenter: parent.verticalCenter
                    text: overlay.stamp(timeline.pressed ? timeline.value : player.position)+"  /  "+overlay.stamp(player.duration)
                    color: "#f4f3f1"; font.pixelSize: 11
                }
            }
            Item {
                id: meta
                visible: overlay.narrow && !overlay.tiny; anchors.top: transport.bottom; width: parent.width; height: 28
                Text {
                    anchors.left: parent.left; anchors.verticalCenter: parent.verticalCenter
                    text: overlay.stamp(timeline.pressed ? timeline.value : player.position)+" / "+overlay.stamp(player.duration)
                    color: "white"; font.pixelSize: 10
                }
            }
            Row {
                visible: !overlay.tiny
                anchors.right: parent.right; anchors.verticalCenter: overlay.narrow ? meta.verticalCenter : transport.verticalCenter
                IconButton { id: muteButton; glyph: player.muted ? "muted" : "volume"; description: player.muted ? "Unmute" : "Mute"; extent: overlay.narrow ? 24 : 30; onClicked: player.toggleMute() }
                SeekBar {
                    id: volume; objectName: "volume"; from: 0; to: 100; height: overlay.narrow ? 24 : 30
                    width: Math.min(62,Math.max(22,overlay.width*0.12))
                    Accessible.name: "Volume"
                    Binding { target: volume; property: "value"; value: player.volume; when: !volume.pressed; restoreMode: Binding.RestoreNone }
                    onMoved: player.setVolume(value)
                }
                IconButton { id: fullButton; glyph: viewer.full ? "restore" : "fullscreen"; description: "Fullscreen"; extent: overlay.narrow ? 24 : 30; onClicked: viewer.toggleFullscreen() }
            }
        }
    }
    Menu {
        id: compactMenu
        popupType: Popup.Window
        MenuItem { text: "Previous media"; enabled: playlist.count>1; onTriggered: playlist.step(-1) }
        MenuItem { text: "Back 10 seconds"; onTriggered: player.seek(-10,true) }
        MenuItem { text: "Forward 30 seconds"; onTriggered: player.seek(30,true) }
        MenuItem { text: "Next media"; enabled: playlist.count>1; onTriggered: playlist.step(1) }
        MenuItem { text: "Volume up"; onTriggered: player.setVolume(player.volume+5) }
        MenuItem { text: "Volume down"; onTriggered: player.setVolume(player.volume-5) }
        MenuItem { text: player.muted ? "Unmute" : "Mute"; onTriggered: player.toggleMute() }
        MenuItem { text: "Fullscreen"; onTriggered: viewer.toggleFullscreen() }
        MenuItem { text: "More options…"; onTriggered: overlay.moreRequested() }
    }
}
