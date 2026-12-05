import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
    id: page
    property var packs: catalogue.installedPacks
    SilicaListView {
        anchors.fill: parent
        model: page.packs
        header: Column {
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Installed language packs") }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                text: qsTr("%1 installed directions · %2").arg(page.packs.length).arg(catalogue.installedStorage)
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                text: qsTr("Tap a model or press and hold to remove it. Each translation direction uses its own model.")
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                visible: text.length>0
                color: Theme.highlightColor
                text: catalogue.removalStatus
            }
        }
        delegate: ListItem {
            id: item
            property string fromCode: modelData.from
            property string toCode: modelData.to
            property bool managed: modelData.managed
            contentHeight: Theme.itemSizeLarge
            function remove(both) {
                var a=fromCode,b=toCode
                remorseAction(both ? qsTr("Removing both directions") : qsTr("Removing model"),function(){
                    if(!catalogue.busy&&!translator.busy){
                        translator.unload()
                        translator.clear()
                        catalogue.removeModel(a,b,both)
                    }
                })
            }
            menu: ContextMenu {
                MenuItem {
                    text: qsTr("Delete this direction")
                    enabled: item.managed && !catalogue.busy && !translator.busy
                    onClicked: item.remove(false)
                }
                MenuItem {
                    text: qsTr("Delete both directions")
                    enabled: item.managed && !catalogue.busy && !translator.busy && catalogue.revision>=0 && catalogue.installed(item.toCode,item.fromCode)
                    onClicked: item.remove(true)
                }
            }
            Column {
                x: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width-2*x
                Label { text: modelData.name; width: parent.width; truncationMode: TruncationMode.Fade }
                Label { text: modelData.size+(modelData.legacy?" · "+qsTr("Manual / legacy model"):""); color: Theme.secondaryColor; font.pixelSize: Theme.fontSizeSmall }
            }
            onClicked: if(managed&&!catalogue.busy&&!translator.busy) openMenu()
        }
        ViewPlaceholder { enabled: page.packs.length===0; text: qsTr("No downloaded languages"); hintText: qsTr("Choose Download language packs in Manage languages") }
        VerticalScrollDecorator {}
    }
}
