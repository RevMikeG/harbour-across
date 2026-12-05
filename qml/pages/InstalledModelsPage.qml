import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
    id: page
    SilicaListView {
        anchors.fill: parent
        header: PageHeader { title: qsTr("Installed models") }
        model: catalogue.installedPacks
        delegate: ListItem {
            id: item
            property string fromCode: modelData.from
            property string toCode: modelData.to
            property bool managed: modelData.managed
            contentHeight: Theme.itemSizeLarge
            menu: ContextMenu {
                MenuItem {
                    text: qsTr("Remove this direction")
                    enabled: item.managed && !catalogue.busy && !translator.busy
                    onClicked: {
                        var a=item.fromCode,b=item.toCode
                        remorseAction(qsTr("Removing model"),function(){if(!catalogue.busy&&!translator.busy){translator.unload();catalogue.removeModel(a,b,false)}})
                    }
                }
                MenuItem {
                    text: qsTr("Remove both downloaded directions")
                    enabled: item.managed && !catalogue.busy && !translator.busy
                    onClicked: {
                        var a=item.fromCode,b=item.toCode
                        remorseAction(qsTr("Removing models"),function(){if(!catalogue.busy&&!translator.busy){translator.unload();catalogue.removeModel(a,b,true)}})
                    }
                }
            }
            Column {
                x: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width-2*x
                Label { text: modelData.name; width: parent.width; truncationMode: TruncationMode.Fade }
                Label { text: modelData.size+(item.managed?"":" · "+qsTr("Manually installed")); color: Theme.secondaryColor; font.pixelSize: Theme.fontSizeSmall }
            }
            onClicked: if(managed&&!catalogue.busy&&!translator.busy) openMenu()
        }
        ViewPlaceholder { enabled: catalogue.installedPacks.length===0; text: qsTr("No installed models") }
        VerticalScrollDecorator {}
    }
}
