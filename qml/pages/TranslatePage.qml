import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
    id: page
    property string fromCode: catalogue.savedLanguage("from","en")
    property string toCode: catalogue.savedLanguage("to","de")
    property bool modelReady: { var revision=catalogue.revision; return translator.available(fromCode,toCode) }
    function resetResult() { translator.clear() }
    function choose(from,to) {
        fromCode=from;toCode=to
        catalogue.saveLanguages(from,to)
        resetResult()
    }
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Theme.paddingLarge
        PullDownMenu {
            MenuItem { text: qsTr("About Lingua"); onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml")) }
            MenuItem { text: qsTr("Universal language pack"); onClicked: pageStack.push(Qt.resolvedUrl("UniversalPage.qml")) }
            MenuItem { text: qsTr("Downloaded languages"); onClicked: pageStack.push(Qt.resolvedUrl("InstalledModelsPage.qml")) }
            MenuItem { text: qsTr("Offline languages"); onClicked: pageStack.push(Qt.resolvedUrl("ModelsPage.qml")) }
            MenuItem { text: qsTr("Clear"); enabled: !translator.busy; onClicked: { source.text=""; translator.clear() } }
        }
        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Lingua") }
            ValueButton {
                width: parent.width
                label: qsTr("From")
                value: catalogue.languageName(page.fromCode)
                enabled: !translator.busy
                onClicked: pageStack.push(Qt.resolvedUrl("LanguagePicker.qml"),{selected: page.fromCode, callback: function(code){page.choose(code,page.toCode)}})
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "⇄"
                enabled: !translator.busy
                onClicked: {
                    var old=page.fromCode
                    var translated=translator.result
                    page.choose(page.toCode,old)
                    if(translated.length>0) source.text=translated
                }
            }
            ValueButton {
                width: parent.width
                label: qsTr("To")
                value: catalogue.languageName(page.toCode)
                enabled: !translator.busy
                onClicked: pageStack.push(Qt.resolvedUrl("LanguagePicker.qml"),{selected: page.toCode, callback: function(code){page.choose(page.fromCode,code)}})
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Get offline languages")
                visible: !page.modelReady
                enabled: !translator.busy
                onClicked: pageStack.push(Qt.resolvedUrl("ModelsPage.qml"))
            }
            SectionHeader { text: qsTr("Original text") }
            TextArea {
                id: source
                width: parent.width
                placeholderText: qsTr("Enter text to translate")
                label: qsTr("Original text")
                enabled: !translator.busy
                onTextChanged: page.resetResult()
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.paddingMedium
                Button { text: qsTr("Paste"); enabled: !translator.busy; onClicked: source.text=Clipboard.text }
                Button { text: qsTr("Clear"); enabled: !translator.busy; onClicked: source.text="" }
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: translator.busy ? qsTr("Cancel") : qsTr("Translate")
                enabled: translator.busy || (page.modelReady && source.text.trim().length>0)
                onClicked: { if(translator.busy) translator.cancel(); else { source.focus=false; translator.translate(source.text,page.fromCode,page.toCode) } }
            }
            BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: translator.busy; visible: running; size: BusyIndicatorSize.Medium }
            SectionHeader { text: qsTr("Translation") }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeLarge
                color: Theme.highlightColor
                text: translator.result || qsTr("Your translation will appear here")
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Copy translation")
                enabled: translator.result.length>0 && !translator.busy
                onClicked: Clipboard.text=translator.result
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
                text: translator.error || (page.modelReady ? qsTr("On-device translation · %1").arg((catalogue.revision>=0)?translator.engineFor(page.fromCode,page.toCode):"") : qsTr("Offline model not installed for this direction."))
            }
        }
        VerticalScrollDecorator {}
    }
}
