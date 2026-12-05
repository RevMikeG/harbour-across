import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
    id: page
    property var all: {var revision=ocr.revision;return ocr.languages()}
    SilicaListView {
        anchors.fill: parent
        model: page.all.filter(function(v){return !search.text || v.name.toLowerCase().indexOf(search.text.toLowerCase())>=0})
        header: Column {
            width: parent.width
            spacing: Theme.paddingSmall
            PageHeader { title: qsTr("Recognition languages") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Download text recognition models separately from translation language packs. Recognition works offline after installation.") }
            SearchField { id: search; width: parent.width; placeholderText: qsTr("Search languages") }
            ProgressBar { width: parent.width; minimumValue: 0; maximumValue: 1; value: ocr.progress; visible: ocr.busy }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: ocr.status; color: Theme.secondaryColor }
        }
        delegate: ListItem {
            id: item
            property string code: modelData.code
            property bool ready: {var revision=ocr.revision;return ocr.installed(code)}
            contentHeight: Theme.itemSizeLarge
            Column {
                x: Theme.horizontalPageMargin; width: parent.width-2*x; anchors.verticalCenter: parent.verticalCenter
                Label { text: modelData.name; width: parent.width; truncationMode: TruncationMode.Fade }
                Label { text: item.ready?qsTr("Installed · tap to remove"):qsTr("Tap to download"); color: Theme.secondaryColor; font.pixelSize: Theme.fontSizeSmall }
            }
            onClicked: if(!ocr.busy){if(ready){var key=code;remorseAction(qsTr("Removing recognition language"),function(){ocr.remove(key)})}else ocr.download(code)}
        }
        VerticalScrollDecorator {}
    }
}
