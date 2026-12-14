import QtQuick
import QtQuick.Controls as QQC
import org.deepin.ds 1.0
import org.deepin.ds.dock 1.0

AppletItem {
    property int dockOrder: 20
    property bool shouldVisible: true
    readonly property bool vertical: Panel.position % 2 !== 0
    implicitWidth: vertical ? Panel.rootObject.dockSize : Panel.rootObject.dockItemMaxSize
    implicitHeight: vertical ? Panel.rootObject.dockItemMaxSize : Panel.rootObject.dockSize

    AppletItemButton {
        id: button
        anchors.fill: parent
        Accessible.name: "DScale"
        icon.name: "io.github.vnschneider.dscale"
        autoClosePopup: true
        property bool launchFailed: false
        QQC.ToolTip.text: launchFailed ? qsTr("Não foi possível abrir o DScale.") : "DScale"
        QQC.ToolTip.visible: hovered || launchFailed
        onClicked: {
            launchFailed = !Applet.openDScale()
            if (launchFailed) errorTimer.restart()
        }
        Timer {
            id: errorTimer
            interval: 3000
            onTriggered: button.launchFailed = false
        }
    }
}
