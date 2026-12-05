import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height
        Column {
            id: column
            width: parent.width
            PageHeader { title: qsTr("Offline languages") }
            Repeater {
                model: [{a:"en",b:"de",label:"English → German"},{a:"de",b:"en",label:"German → English"},{a:"en",b:"fr",label:"English → French"},{a:"fr",b:"en",label:"French → English"}]
                delegate: Column {
                    width: column.width
                    SectionHeader { text: modelData.label }
                    Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; text: translator.available(modelData.a,modelData.b) ? qsTr("Installed") : qsTr("Not installed"); color: Theme.secondaryColor }
                }
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                text: qsTr("This development preview uses locally installed language packs. Automatic downloads will follow.")
                color: Theme.secondaryColor
            }
        }
        VerticalScrollDecorator {}
    }
}
