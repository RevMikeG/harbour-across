import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
    id: page
    property string selected
    property var callback
    property var choices: catalogue.installedLanguages
    SilicaListView {
        anchors.fill: parent
        header: PageHeader { title: qsTr("Choose language") }
        model: page.choices
        delegate: BackgroundItem {
            width: ListView.view.width
            Label {
                x: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                text: modelData.name
                color: highlighted || modelData.code===page.selected ? Theme.highlightColor : Theme.primaryColor
            }
            onClicked: {
                if(page.callback)page.callback(modelData.code)
                pageStack.pop()
            }
        }
        ViewPlaceholder { enabled: page.choices.length===0; text: qsTr("No languages available") }
        VerticalScrollDecorator {}
    }
}
