import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
Window {
    id: dialog
    title: "RViewer settings"
    flags: Qt.Dialog | Qt.WindowTitleHint | Qt.WindowCloseButtonHint
    modality: Qt.WindowModal
    width: 452; height: 487; minimumWidth: 350; minimumHeight: 320
    color: "#202224"
    function present() { show(); raise(); requestActivate() }
    component Caption: Label {
        color: "#eeedeb"; font.pixelSize: 13
        Layout.fillWidth: true; wrapMode: Text.WordWrap
    }
    component Choice: RowLayout {
        id: choice
        required property string caption
        required property string setting
        required property var labels
        required property var keys
        Layout.fillWidth: true
        Caption { text: choice.caption }
        ComboBox {
            model: choice.labels; currentIndex: choice.keys.indexOf(prefs.values[choice.setting])
            Layout.preferredWidth: 159
            onActivated: index => prefs.set(choice.setting,choice.keys[index])
        }
    }
    component NumberOption: RowLayout {
        id: option
        required property string caption
        required property string setting
        required property int low
        required property int high
        property int step: 1
        Layout.fillWidth: true
        Caption { text: option.caption }
        SpinBox {
            from: option.low; to: option.high; stepSize: option.step; editable: true
            value: prefs.values[option.setting]; Layout.preferredWidth: 114
            onValueModified: prefs.set(option.setting,value)
        }
    }
    component Toggle: CheckBox {
        required property string setting
        checked: prefs.values[setting]
        onClicked: prefs.set(setting,checked)
    }
    ColumnLayout {
        anchors.fill: parent; anchors.margins: 16; spacing: 10
        TabBar {
            id: tabs; Layout.fillWidth: true
            TabButton { text: "Window" }
            TabButton { text: "Playback" }
            TabButton { text: "Shortcuts" }
        }
        ScrollView {
            id: scroller
            Layout.fillWidth: true; Layout.fillHeight: true; clip: true
            contentWidth: availableWidth
            ColumnLayout {
                width: scroller.availableWidth-10; spacing: 6
                ColumnLayout {
                    visible: tabs.currentIndex===0; Layout.fillWidth: true; spacing: 6
                    NumberOption { caption: "Initial fit (% of work area)"; setting: "initialFit"; low: 25; high: 100; step: 5 }
                    Toggle { text: "Lock aspect ratio"; setting: "lockAspect" }
                    NumberOption { caption: "Resize edge width (DIP)"; setting: "edgeWidth"; low: 3; high: 16 }
                    NumberOption { caption: "Wheel resize step (%)"; setting: "wheelStep"; low: 1; high: 40 }
                    Choice { caption: "Window position"; setting: "position"; keys: ["current","monitor","remember"]; labels: ["Keep center","Center on monitor","Remember center"] }
                    Choice { caption: "Unlocked scaling"; setting: "scaling"; keys: ["fit","fill","stretch"]; labels: ["Fit","Fill","Stretch"] }
                    Choice { caption: "Fullscreen scaling"; setting: "fullscreenScaling"; keys: ["fit","fill"]; labels: ["Fit","Fill"] }
                    Choice { caption: "Image transparency"; setting: "background"; keys: ["transparent","solid","checkerboard"]; labels: ["Transparent","Solid charcoal","Checkerboard"] }
                    Toggle { text: "Always on top"; setting: "onTop" }
                    Button { text: "Manage file associations…"; onClicked: media.defaultApps() }
                }
                ColumnLayout {
                    visible: tabs.currentIndex===1; Layout.fillWidth: true; spacing: 8
                    Toggle { text: "Play videos when opened"; setting: "autoplay" }
                    Toggle { text: "Remember playback position"; setting: "rememberPosition" }
                    NumberOption { caption: "Hide controls after (ms)"; setting: "hideDelay"; low: 400; high: 10000; step: 100 }
                    NumberOption { caption: "Default volume (%)"; setting: "volume"; low: 0; high: 100 }
                    Choice { caption: "Default speed"; setting: "speed"; keys: [0.25,0.5,0.75,1,1.25,1.5,2,3,4]; labels: ["0.25×","0.5×","0.75×","1×","1.25×","1.5×","2×","3×","4×"] }
                    Choice { caption: "Hardware decoding"; setting: "hwdec"; keys: ["auto-copy","no","d3d11va-copy"]; labels: ["Automatic","Software","D3D11 copy-back"] }
                }
                ColumnLayout {
                    visible: tabs.currentIndex===2; Layout.fillWidth: true; spacing: 4
                    Repeater {
                        model: prefs.shortcuts
                        delegate: RowLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            Caption { text: modelData.label }
                            TextField {
                                text: modelData.key; readOnly: modelData.id==="close"; Layout.preferredWidth: 115
                                Accessible.name: modelData.label
                                selectByMouse: true; onActiveFocusChanged: if (activeFocus) selectAll()
                                onEditingFinished: {
                                    if (text===modelData.key) return
                                    const message=prefs.setShortcut(modelData.id,text)
                                    if (message) { dialog.feedback=message; text=modelData.key }
                                    else dialog.feedback=""
                                }
                            }
                        }
                    }
                }
            }
        }
        Label { visible: dialog.feedback.length>0; text: dialog.feedback; wrapMode: Text.WordWrap; Layout.fillWidth: true; color: "#e9c18d" }
        RowLayout {
            Layout.fillWidth: true
            Button { text: "Restore defaults"; onClicked: { prefs.restoreDefaults(); dialog.feedback="" } }
            Item { Layout.fillWidth: true }
            Button { text: "Done"; onClicked: dialog.close() }
        }
    }
    property string feedback: ""
    Shortcut { sequence: "Esc"; onActivated: dialog.close() }
}
