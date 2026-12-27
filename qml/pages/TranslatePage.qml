// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
    id: page

    property string speakingSide: ""
    property bool working: translator.busy || speech.busy || tts.busy || voiceModels.busy

    function listen(text, code) {
        if (!tts.ready(code)) {
            pageStack.push(Qt.resolvedUrl("VoiceModelsPage.qml"), {language: code})
            return
        }
        source.focus = false
        translator.unload()
        tts.speak(text, code)
    }

    Connections {
        target: speech
        onRecognised: {
            source.text = text
        }
    }

    onStatusChanged: {
        if (status !== PageStatus.Active && speech.recording)
            speech.cancel()
    }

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
            MenuItem { text: qsTr("Settings"); enabled: !page.working; onClicked: pageStack.push(Qt.resolvedUrl("SettingsPage.qml")) }
            MenuItem { text: qsTr("Proton Translate (online)"); enabled: !page.working && !ocr.busy; onClicked: { source.focus = false; translator.unload(); pageStack.push(Qt.resolvedUrl("ProtonTranslatePage.qml")) } }
            MenuItem { text: qsTr("History and favourites"); enabled: !page.working; onClicked: pageStack.push(Qt.resolvedUrl("HistoryPage.qml"),{restoreEntry:function(entry){page.choose(entry.from,entry.to);source.text=entry.source;translator.restore(entry.target,entry.engine)}}) }
            MenuItem { text: qsTr("Translate from image"); enabled: !page.working&&!ocr.busy; onClicked: {translator.unload();pageStack.push(Qt.resolvedUrl("ImageTranslatePage.qml"),{originalLanguage:page.fromCode,useText:function(text,code){page.choose(code,page.toCode);source.text=text}})} }
        }
        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Across") }
            Row {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                spacing: Theme.paddingSmall
                property real selectorWidth: (width - swapButton.width - 2*spacing)/2
                BackgroundItem {
                    width: parent.selectorWidth
                    height: Theme.itemSizeMedium
                    enabled: !page.working
                    onClicked: pageStack.push(Qt.resolvedUrl("LanguagePicker.qml"),{selected: page.fromCode, callback: function(code){page.choose(code,page.toCode)}})
                    Column {
                        width: parent.width
                        anchors.verticalCenter: parent.verticalCenter
                        Label { width: parent.width; text: qsTr("From"); font.pixelSize: Theme.fontSizeExtraSmall; color: Theme.secondaryColor; horizontalAlignment: Text.AlignHCenter }
                        Label { width: parent.width; text: catalogue.languageName(page.fromCode); color: Theme.highlightColor; elide: Text.ElideRight; horizontalAlignment: Text.AlignHCenter }
                    }
                }
                IconButton {
                    id: swapButton
                    anchors.verticalCenter: parent.verticalCenter
                    icon.source: Qt.resolvedUrl("../icons/swap-languages.svg")
                    Accessible.name: qsTr("Swap languages")
                    enabled: !page.working
                    onClicked: {
                        var old=page.fromCode
                        var translated=translator.result
                        page.choose(page.toCode,old)
                        if(translated.length>0) source.text=translated
                    }
                }
                BackgroundItem {
                    width: parent.selectorWidth
                    height: Theme.itemSizeMedium
                    enabled: !page.working
                    onClicked: pageStack.push(Qt.resolvedUrl("LanguagePicker.qml"),{selected: page.toCode, choices: page.usablePartners(page.fromCode,false), callback: function(code){page.choose(page.fromCode,code)}})
                    Column {
                        width: parent.width
                        anchors.verticalCenter: parent.verticalCenter
                        Label { width: parent.width; text: qsTr("To"); font.pixelSize: Theme.fontSizeExtraSmall; color: Theme.secondaryColor; horizontalAlignment: Text.AlignHCenter }
                        Label { width: parent.width; text: catalogue.languageName(page.toCode); color: Theme.highlightColor; elide: Text.ElideRight; horizontalAlignment: Text.AlignHCenter }
                    }
                }
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Download language packs")
                visible: !page.modelReady
                enabled: !page.working
                onClicked: pageStack.push(Qt.resolvedUrl("ModelsPage.qml"))
            }
            SectionHeader { text: qsTr("Original text") }

            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                running: speech.busy && !speech.recording
                visible: running
                size: BusyIndicatorSize.Medium
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor
                visible: speech.status.length > 0 && (speech.busy || speech.status !== "Ready")
                text: speech.status
            }

            TextArea {
                id: source
                width: parent.width
                placeholderText: qsTr("Enter text to translate")
                enabled: !page.working
                onTextChanged: page.resetResult()
            }
            Row {
                id: sourceActions
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                spacing: Theme.paddingSmall
                property real actionWidth: (width - 3*spacing)/4
                IconButton {
                    width: sourceActions.actionWidth
                    icon.source: speech.busy ? "image://theme/icon-m-cancel" : Qt.resolvedUrl("../icons/microphone.svg")
                    enabled: !translator.busy && !ocr.busy && !tts.busy && !voiceModels.busy
                    Accessible.name: speech.recording ? qsTr("Stop recording") : speech.busy ? qsTr("Cancel recognition") : qsTr("Record speech")
                onClicked: {
                    source.focus = false

                    if (speech.recording) {
                        speech.stopRecording()
                    } else if (speech.busy) {
                        speech.cancel()
                    } else {
                        if (!speechModels.supports(page.fromCode)) {
                            speech.startRecording(page.fromCode)
                        } else if (!speechModels.ready()) {
                            pageStack.push(
                                Qt.resolvedUrl("SpeechModelsPage.qml")
                            )
                        } else {
                            translator.unload()
                            speech.startRecording(page.fromCode)
                        }
                    }
                }

                }
                IconButton {
                    width: sourceActions.actionWidth
                    icon.source: tts.busy && page.speakingSide === "source" ? "image://theme/icon-m-cancel" : Qt.resolvedUrl("../icons/speaker.svg")
                    Accessible.name: qsTr("Listen to original")
                    enabled: (tts.busy && page.speakingSide === "source") || (!page.working && !ocr.busy && source.text.trim().length > 0)
                    onClicked: {
                        if (tts.busy) tts.cancel()
                        else { page.speakingSide="source"; page.listen(source.text,page.fromCode) }
                    }
                }
                IconButton {
                    width: sourceActions.actionWidth
                    icon.source: "image://theme/icon-m-clipboard"
                    Accessible.name: qsTr("Paste")
                    enabled: !page.working
                    onClicked: source.text=Clipboard.text
                }
                IconButton {
                    width: sourceActions.actionWidth
                    icon.source: "image://theme/icon-m-clear"
                    Accessible.name: qsTr("Clear original text")
                    enabled: !page.working && source.text.length>0
                    onClicked: source.text=""
                }
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: translator.busy ? qsTr("Cancel") : qsTr("Translate")
                enabled: !speech.busy && !tts.busy && !voiceModels.busy && (translator.busy || (page.modelReady && source.text.trim().length>0))
                onClicked: { if(translator.busy) translator.cancel(); else { source.focus=false; translator.translate(source.text,page.fromCode,page.toCode) } }
            }
            BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: translator.busy; visible: running; size: BusyIndicatorSize.Medium }
            ProgressBar { width: parent.width; minimumValue: 0; maximumValue: 1; value: translator.progress; visible: translator.busy && translator.progress>0 }




            SectionHeader { text: qsTr("Translation") }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeLarge
                color: translator.result.length ? Theme.highlightColor : Theme.secondaryColor
                text: translator.result || qsTr("Your translation will appear here")
            }


            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.paddingMedium
                IconButton {
                    icon.source: tts.busy && page.speakingSide === "target" ? "image://theme/icon-m-cancel" : Qt.resolvedUrl("../icons/speaker.svg")
                    Accessible.name: qsTr("Listen to translation")
                    enabled: (tts.busy && page.speakingSide === "target") || (!page.working && !ocr.busy && translator.result.length > 0)
                    onClicked: {
                        if (tts.busy) tts.cancel()
                        else { page.speakingSide="target"; page.listen(translator.result,page.toCode) }
                    }
                }
                IconButton {
                    icon.source: "image://theme/icon-m-clipboard"
                    Accessible.name: qsTr("Copy translation")
                    enabled: translator.result.length>0 && !page.working
                    onClicked: Clipboard.text=translator.result
                }
                IconButton {
                    property bool favourite: { var revision=historyStore.revision; return historyStore.isFavourite(source.text,translator.result,page.fromCode,page.toCode) }
                    icon.source: Qt.resolvedUrl(favourite ? "../icons/favourite-on.svg" : "../icons/favourite-off.svg")
                    Accessible.name: favourite ? qsTr("Remove from favourites") : qsTr("Add to favourites")
                    enabled: translator.result.length>0 && !page.working
                    onClicked: historyStore.toggleCurrent(source.text,translator.result,page.fromCode,page.toCode,translator.resultEngine)
                }
            }

            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                running: tts.busy && !tts.playing
                visible: running
                size: BusyIndicatorSize.Medium
            }



            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap

                font.pixelSize: Theme.fontSizeSmall
                color: Theme.secondaryColor

                visible: tts.status.length > 0

                text: tts.status
            }



            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; visible: historyStore.error.length>0; text: historyStore.error }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
                text: translator.error || (translator.result.length ? qsTr("On-device translation · %1").arg(translator.resultEngine) : page.modelReady ? qsTr("Ready for offline translation") : qsTr("Offline model not installed for this direction."))
            }
        }
        VerticalScrollDecorator {}
    }
}
