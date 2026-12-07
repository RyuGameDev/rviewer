import QtQuick
import QtQuick.Controls.Basic
import RViewer.Native 1.0
Item {
    id: root
    objectName: "viewerRoot"
    width: 392; height: 236; clip: true; focus: true
    readonly property bool isImage: media.kind==="image"
    readonly property bool isVideo: media.kind==="video"
    readonly property bool blank: media.kind==="empty" || media.kind==="error"
    readonly property string scaling: viewer.full ? prefs.values.fullscreenScaling : (prefs.values.lockAspect ? "fit" : prefs.values.scaling)
    function action(id) {
        switch (id) {
        case "rotateLeft": media.rotate(-1); break
        case "rotateRight": media.rotate(1); break
        case "rotateReset": media.rotate(0); break
        case "left": playlist.step(-1); break
        case "right": playlist.step(1); break
        case "previous": playlist.step(-1); break
        case "next": playlist.step(1); break
        case "pause": if (isVideo) player.togglePause(); break
        case "louder": if (isVideo) player.setVolume(player.volume+5); break
        case "quieter": if (isVideo) player.setVolume(player.volume-5); break
        case "mute": if (isVideo) player.toggleMute(); break
        case "fullscreen": viewer.toggleFullscreen(); break
        case "escape": viewer.full ? viewer.toggleFullscreen() : viewer.closeViewer(); break
        case "open": media.openFiles(); break
        case "onTop": prefs.set("onTop",!prefs.values.onTop); break
        case "fit": viewer.fit(); break
        case "original": viewer.fit(true); break
        case "minimize": viewer.minimize(); break
        case "lock": prefs.set("lockAspect",!prefs.values.lockAspect); break
        case "close": viewer.closeViewer(); break
        }
    }
    Rectangle {
        anchors.fill: parent
        color: root.blank ? "#202224" : (root.isVideo || viewer.full ? "#000000" :
            (prefs.values.background==="solid" ? "#282a2b" : "transparent"))
    }
    Image {
        visible: root.isImage && prefs.values.background==="checkerboard"
        anchors.fill: parent; source: "qrc:/assets/checker.svg"; fillMode: Image.Tile
    }
    ImageSurface {
        id: picture; objectName: "imageSurface"
        visible: root.isImage; source: images; rotation: media.angle
        anchors.centerIn: parent
        property point offset: Qt.point(0, 0)
        readonly property real limitX: Math.max(0, ((turned ? height : width) * scale - root.width) / 2)
        readonly property real limitY: Math.max(0, ((turned ? width : height) * scale - root.height) / 2)
        anchors.horizontalCenterOffset: Math.max(-limitX, Math.min(limitX, offset.x))
        anchors.verticalCenterOffset: Math.max(-limitY, Math.min(limitY, offset.y))
        function zoomAt(factor, point) {
            if (!root.isImage || !isFinite(factor) || factor <= 0) return
            const next = Math.max(0.25, Math.min(16, scale * factor))
            if (next === scale) return
            const ratio = next / scale
            const x = point.x - root.width / 2
            const y = point.y - root.height / 2
            const dx = x + (anchors.horizontalCenterOffset - x) * ratio
            const dy = y + (anchors.verticalCenterOffset - y) * ratio
            scale = next
            offset = Qt.point(Math.max(-limitX, Math.min(limitX, dx)),
                              Math.max(-limitY, Math.min(limitY, dy)))
        }
        function resetZoom() { scale = 1; offset = Qt.point(0, 0) }
        readonly property bool turned: media.angle%180!==0
        readonly property real w: turned ? root.height : root.width
        readonly property real h: turned ? root.width : root.height
        readonly property real iw: Math.max(1,media.pixels.width)
        readonly property real ih: Math.max(1,media.pixels.height)
        readonly property real factor: root.scaling==="fill" ? Math.max(w/iw,h/ih) : Math.min(w/iw,h/ih)
        width: root.scaling==="stretch" ? w : iw*factor
        height: root.scaling==="stretch" ? h : ih*factor
    }
    MpvSurface { id: video; objectName: "videoSurface"; anchors.centerIn: parent; visible: root.isVideo; source: player
        rotation: media.angle
        width: media.angle % 180 ? root.height : root.width
        height: media.angle % 180 ? root.width : root.height }
    Connections {
        target: viewer
        function onPointerMoved() { if (root.isVideo) controls.reveal() }
        function onImageViewReset() { picture.resetZoom() }
    }
    MouseArea {
        id: mediaMouse; objectName: "mediaMouse"
        anchors.fill: parent; acceptedButtons: Qt.LeftButton|Qt.RightButton; hoverEnabled: true
        cursorShape: root.isVideo && !controls.showing ? Qt.BlankCursor : Qt.ArrowCursor
        property point origin
        property bool moved: false
        onPressed: mouse => { origin=Qt.point(mouse.x,mouse.y); moved=false }
        onPositionChanged: mouse => {
            if ((pressedButtons & Qt.LeftButton) && !moved &&
                    Math.hypot(mouse.x-origin.x,mouse.y-origin.y)>=Qt.styleHints.startDragDistance) {
                moved=true; viewer.moveMedia()
            }
        }
        onClicked: mouse => { if (mouse.button===Qt.RightButton && !moved) contextMenu.popup() }
        onDoubleClicked: mouse => { if (mouse.button===Qt.LeftButton && !moved) viewer.toggleFullscreen() }
        onWheel: event => {
            const steps=event.angleDelta.y ? event.angleDelta.y/120 : event.pixelDelta.y/90
            if (root.isImage && (event.modifiers & Qt.ControlModifier))
                picture.zoomAt(Math.pow(2, steps / 4), Qt.point(event.x, event.y))
            else
                viewer.wheel(steps)
            event.accepted=true
        }
        PinchHandler {
            target: null
            enabled: root.isImage && !contextMenu.opened && !settingsWindow.visible && !info.visible && !historyPanel.visible
            acceptedDevices: PointerDevice.TouchPad | PointerDevice.TouchScreen
            onScaleChanged: delta => picture.zoomAt(delta, centroid.position)
        }
    }
    Column {
        anchors.centerIn: parent; width: Math.max(0,parent.width-36)
        spacing: 12; visible: root.blank
        Row {
            anchors.horizontalCenter: parent.horizontalCenter; spacing: 9
            Image { width: 30; height: 30; source: "qrc:/assets/mark.svg"; sourceSize: Qt.size(64,64) }
            Text { text: "RViewer"; color: "#f1efeb"; font.pixelSize: 24; font.weight: Font.DemiBold; anchors.verticalCenter: parent.verticalCenter }
        }
        Text {
            width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap
            color: "#c6c4c1"; font.pixelSize: 13
            text: media.kind==="error" ? media.error : "Drop an image or video here"
        }
        Button {
            id: openButton; objectName: "openButton"
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Open files…"; onClicked: media.openFiles()
            contentItem: Text { text: openButton.text; color: "#202224"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.weight: Font.DemiBold }
            background: Rectangle { radius: 4; color: openButton.down ? "#d2b080" : (openButton.hovered ? "#f0d4ae" : "#e4be89") }
            implicitWidth: 104; implicitHeight: 32
        }
        HistoryButton {
            objectName: "homeHistory"
            anchors.horizontalCenter: parent.horizontalCenter
            onClicked: historyPanel.present()
        }
    }
    Text {
        visible: media.busy; anchors.centerIn: parent; text: "Opening…"; color: "white"
        style: Text.Outline; styleColor: "#55222222"
    }
    VideoControls {
        id: controls; objectName: "videoControls"; anchors.fill: parent; visible: root.isVideo
        menuOpen: contextMenu.opened || settingsWindow.visible || info.visible || historyPanel.visible
        onMoreRequested: contextMenu.popup()
        onHistoryRequested: historyPanel.present()
    }
    HistoryButton {
        objectName: "mediaHistory"
        visible: !root.blank && !(root.isVideo && controls.tiny)
        compact: root.width < 216 || root.height < 112
        anchors.top: parent.top; anchors.right: parent.right
        anchors.margins: Math.min(10, Math.floor(Math.min(root.width,root.height)/8))
        width: Math.max(0,Math.min(implicitWidth,parent.width-2*anchors.margins))
        height: Math.max(0,Math.min(implicitHeight,parent.height-2*anchors.margins))
        onClicked: historyPanel.present()
    }
    HistoryDialog { id: historyPanel; transientParent: viewer }
    ContextMenu { id: contextMenu; onHistoryRequested: historyPanel.present(); onSettingsRequested: settingsWindow.present(); onInformationRequested: info.present() }
    SettingsDialog { id: settingsWindow; transientParent: viewer }
    MediaInformation { id: info; transientParent: viewer }
    Instantiator {
        model: prefs.shortcuts
        delegate: Shortcut {
            required property var modelData
            sequence: modelData.key; context: Qt.WindowShortcut
            enabled: !contextMenu.opened && !controls.dragging && !settingsWindow.visible && !info.visible && !historyPanel.visible && viewer.active
            onActivated: root.action(modelData.id)
        }
    }
    DropArea { anchors.fill: parent; onDropped: drop => { if (drop.hasUrls) { media.drop(drop.urls); drop.acceptProposedAction() } } }
    Rectangle {
        id: toast
        anchors.horizontalCenter: parent.horizontalCenter; anchors.top: parent.top; anchors.topMargin: 12
        visible: toastTime.running; color: "#df252729"; radius: 3
        width: Math.min(parent.width,toastLabel.implicitWidth+18); height: toastLabel.implicitHeight+10
        Text { id: toastLabel; anchors.centerIn: parent; width: parent.width-12; wrapMode: Text.WordWrap; color: "white"; horizontalAlignment: Text.AlignHCenter; font.pixelSize: 12 }
        Timer { id: toastTime; interval: 2500 }
        Connections { target: media; function onNotice(text) { toastLabel.text=text; toastTime.restart() } }
    }
}
