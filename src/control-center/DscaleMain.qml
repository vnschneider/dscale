import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.deepin.dcc 1.0

DccObject {
    DccObject {
        parentName: "dscale"
        name: "monitorStatus"
        displayName: qsTr("Estado dos monitores")
        pageType: DccObject.Item
        page: ColumnLayout {
            Component.onCompleted: dccData.refresh()
            Label {
                Layout.fillWidth: true
                text: dccData.busy ? qsTr("Consultando monitores…") : dccData.report
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
            }
            RowLayout {
                Button {
                    text: qsTr("Atualizar")
                    enabled: !dccData.busy
                    onClicked: dccData.refresh()
                }
                Button {
                    text: qsTr("Abrir DScale")
                    onClicked: launchError.visible = !dccData.openDScale()
                }
            }
            Label {
                id: launchError
                visible: false
                text: qsTr("Não foi possível abrir o DScale.")
            }
        }
    }
}
