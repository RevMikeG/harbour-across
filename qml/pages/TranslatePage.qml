import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
    id: page
    property string fromCode: catalogue.savedLanguage("from","en")
    property string toCode: catalogue.savedLanguage("to","de")
    property bool modelReady: { var revision=catalogue.revision; return translator.available(fromCode,toCode) }
    function usablePartners(code, reverse) {
        var revision=catalogue.revision
        var choices=catalogue.installedLanguages
        var result=[]
        for(var i=0;i<choices.length;i++) {
            if(reverse ? translator.available(choices[i].code,code) : translator.available(code,choices[i].code)) result.push(choices[i])
        }
        return result
    }
    function resetResult() { if(speech.busy)speech.stop();translator.clear() }
    function choose(from,to) {
        fromCode=from;toCode=to
        catalogue.saveLanguages(from,to)
        resetResult()
    }
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Theme.paddingLarge
        PullDownMenu {
            MenuItem { text: qsTr("History and favourites"); enabled: !translator.busy; onClicked: pageStack.push(Qt.resolvedUrl("HistoryPage.qml"),{restoreEntry:function(entry){page.choose(entry.from,entry.to);source.text=entry.source;translator.restore(entry.target,entry.engine)}}) }
            MenuItem { text: qsTr("About Lingua"); onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml")) }
            MenuItem { text: qsTr("Settings"); enabled: !translator.busy; onClicked: pageStack.push(Qt.resolvedUrl("SettingsPage.qml")) }
            MenuItem { text: qsTr("Manage languages"); onClicked: pageStack.push(Qt.resolvedUrl("ManageLanguagesPage.qml")) }
            MenuItem { text: qsTr("Translate from image"); enabled: !translator.busy&&!ocr.busy; onClicked: {translator.unload();pageStack.push(Qt.resolvedUrl("ImageTranslatePage.qml"),{originalLanguage:page.fromCode,useText:function(text,code){page.choose(code,page.toCode);source.text=text}})} }
            MenuItem { text: qsTr("Clear translation"); enabled: !translator.busy; onClicked: { source.text=""; translator.clear() } }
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
                onClicked: pageStack.push(Qt.resolvedUrl("LanguagePicker.qml"),{selected: page.toCode, choices: page.usablePartners(page.fromCode,false), callback: function(code){page.choose(page.fromCode,code)}})
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Download language packs")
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
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: speech.busy&&speech.section==="source"?qsTr("Stop speech"):qsTr("Listen to original"); visible: speech.supported(page.fromCode); enabled: !translator.busy&&source.text.trim().length>0&&(!speech.busy||speech.section==="source"); onClicked: {if(speech.busy)speech.stop();else speech.say(source.text,page.fromCode,"source")} }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: translator.busy ? qsTr("Cancel") : qsTr("Translate")
                enabled: translator.busy || (page.modelReady && source.text.trim().length>0)
                onClicked: { if(translator.busy) translator.cancel(); else { speech.stop(); source.focus=false; translator.translate(source.text,page.fromCode,page.toCode) } }
            }
            BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: translator.busy; visible: running; size: BusyIndicatorSize.Medium }
            ProgressBar { width: parent.width; minimumValue: 0; maximumValue: 1; value: translator.progress; visible: translator.busy && translator.progress>0 }
            SectionHeader { text: qsTr("Translation") }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeLarge
                color: Theme.highlightColor
                text: translator.result || qsTr("Your translation will appear here")
            }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: speech.busy&&speech.section==="target"?qsTr("Stop speech"):qsTr("Listen to translation"); visible: speech.supported(page.toCode)&&translator.result.length>0; enabled: !translator.busy&&(!speech.busy||speech.section==="target"); onClicked: {if(speech.busy)speech.stop();else speech.say(translator.result,page.toCode,"target")} }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; visible: speech.status.length>0; text: speech.status }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Copy translation")
                enabled: translator.result.length>0 && !translator.busy
                onClicked: Clipboard.text=translator.result
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: translator.result.length>0
                enabled: !translator.busy
                text: {var revision=historyStore.revision;return historyStore.isFavourite(source.text,translator.result,page.fromCode,page.toCode)?qsTr("Remove from favourites"):qsTr("Add to favourites")}
                onClicked: historyStore.toggleCurrent(source.text,translator.result,page.fromCode,page.toCode,translator.resultEngine)
            }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; visible: historyStore.error.length>0; text: historyStore.error }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
                text: translator.error || (page.modelReady ? qsTr("On-device translation · %1").arg((catalogue.revision>=0 && (translator.preferUniversal || !translator.preferUniversal))?translator.engineFor(page.fromCode,page.toCode):"") : qsTr("Offline model not installed for this direction."))
            }
        }
        VerticalScrollDecorator {}
    }
}
