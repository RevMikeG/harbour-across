import QtQuick 2.6
import Sailfish.Silica 1.0

Page {
    id: page
    property string language: ""
    property var choices: voiceModels.available("")
    property string query: ""
    function filtered() {
        var revision = voiceModels.revision
        var all = voiceModels.available(language)
        var result = []
        var needle = query.toLowerCase().trim()
        for (var i=0; i<all.length; ++i) {
            var v=all[i]
            var label=voiceModels.localeName(v.locale)
            if (!needle || (label+" "+v.name+" "+v.quality).toLowerCase().indexOf(needle)>=0)
                result.push(v)
        }
        return result
    }
    SilicaListView {
        anchors.fill: parent
        model: page.filtered()
        header: Column {
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Speech synthesis voices") }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                text: page.language ? catalogue.languageName(page.language) : qsTr("Download neural voices for offline playback.")
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: page.language !== ""
                text: qsTr("Show all languages")
                enabled: !voiceModels.busy
                onClicked: page.language=""
            }
            SearchField {
                width: parent.width
                placeholderText: qsTr("Search voices")
                onTextChanged: page.query=text
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                visible: voiceModels.status.length>0
                text: voiceModels.status
            }
            ProgressBar {
                width: parent.width
                visible: voiceModels.busy
                minimumValue: 0
                maximumValue: 1
                value: voiceModels.progress
                label: voiceModels.installing ? qsTr("Installing voice") : qsTr("Downloading voice")
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: voiceModels.busy
                text: qsTr("Cancel")
                onClicked: voiceModels.cancel()
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                visible: page.language !== "" && !voiceModels.supports(page.language)
                text: qsTr("No neural voices are available for this language.")
            }
        }
        delegate: ListItem {
            id: item
            property var voice: modelData
            property bool installed: { var revision=voiceModels.revision; return voiceModels.installed(voice.id) }
            property bool selected: { var revision=voiceModels.revision; return voiceModels.selected(voice.language)===voice.id }
            contentHeight: details.height + 2*Theme.paddingMedium
            menu: ContextMenu {
                MenuItem {
                    text: qsTr("Remove voice")
                    visible: item.installed
                    enabled: !voiceModels.busy && !tts.busy
                    onClicked: voiceModels.remove(item.voice.id)
                }
            }
            onClicked: {
                if (voiceModels.busy || tts.busy) return
                if (installed) voiceModels.select(voice.id)
                else voiceModels.download(voice.id)
            }
            Column {
                id: details
                x: Theme.horizontalPageMargin
                y: Theme.paddingMedium
                width: parent.width-2*x
                Label {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: voiceModels.localeName(item.voice.locale)+" — "+item.voice.name
                    color: item.highlighted ? Theme.highlightColor : Theme.primaryColor
                }
                Label {
                    width: parent.width
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.secondaryColor
                    text: item.voice.quality+" · "+(item.selected ? qsTr("Selected") : item.installed ? qsTr("Installed — tap to select") : qsTr("Download")+" "+voiceModels.storage(item.voice.id))
                }
            }
        }
        VerticalScrollDecorator {}
    }
}
