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
    property string language: ""
    property string activeVoice: ""
    property string query: ""
    property bool installedOnly: false
    function filtered() {
        var revision = voiceModels.revision
        var all = voiceModels.available(language)
        var result = []
        var needle = query.toLowerCase().trim()
        for (var i=0; i<all.length; ++i) {
            var v=all[i]
            var label=voiceModels.localeName(v.locale)
            if (installedOnly && !voiceModels.installed(v.id)) continue
            if (!needle || (label+" "+v.name+" "+v.quality).toLowerCase().indexOf(needle)>=0)
                result.push(v)
        }
        return result
    }
    SilicaListView {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: transferPanel.visible ? transferPanel.top : parent.bottom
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
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                text: qsTr("Built-in speech works offline. More neural voices will be added as their licences are verified.")
            }
            TextSwitch {
                text: qsTr("Installed voices only")
                checked: page.installedOnly
                onCheckedChanged: page.installedOnly=checked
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
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                visible: page.language !== "" && !voiceModels.supports(page.language)
                text: qsTr("No neural voices are available for this language.")
            }
        }
        ViewPlaceholder {
            enabled: !voiceModels.busy && page.filtered().length===0
            text: page.installedOnly ? qsTr("No installed voices match") : qsTr("No matching voices")
        }
        delegate: ListItem {
            id: item
            property var voice: modelData
            property bool installed: { var revision=voiceModels.revision; return voiceModels.installed(voice.id) }
            property bool selected: { var revision=voiceModels.revision; return voiceModels.selected(voice.language)===voice.id }
            contentHeight: details.height + 2*Theme.paddingMedium
            menu: ContextMenu {
                MenuItem {
                    text: qsTr("Licence and attribution")
                    onClicked: pageStack.push(
                        Qt.resolvedUrl("VoiceLicencePage.qml"),
                        { voice: item.voice }
                    )
                }
                MenuItem {
                    text: qsTr("Remove voice")
                    visible: item.installed
                    enabled: !voiceModels.busy && !tts.busy
                    onClicked: { var key=item.voice.id; item.remorseAction(qsTr("Removing voice"), function(){ if (!voiceModels.busy && !tts.busy) voiceModels.remove(key) }) }
                }
            }
            onClicked: {
                if (voiceModels.busy || tts.busy) return
                if (installed) voiceModels.select(voice.id)
                else { page.activeVoice=voiceModels.localeName(voice.locale)+" — "+voice.name; voiceModels.download(voice.id) }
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
                    color: item.highlighted || item.selected ? Theme.highlightColor : Theme.primaryColor
                }
                Label {
                    width: parent.width
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: Theme.secondaryColor
                    text: item.voice.license
                          ? qsTr("Licence: %1").arg(item.voice.license)
                          : qsTr("Licence review pending")
                }
                Label {
                    width: parent.width
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontSizeSmall
                    color: Theme.secondaryColor
                    text: item.voice.quality+" · "+(voiceModels.busy && voiceModels.downloading===item.voice.id ? (voiceModels.installing ? qsTr("Installing…") : qsTr("Downloading %1%").arg(Math.floor(voiceModels.progress*100))) : item.selected ? qsTr("Selected") : item.installed ? qsTr("Installed — tap to select") : qsTr("Download")+" "+voiceModels.storage(item.voice.id))
                }
            }
        }
        VerticalScrollDecorator {}
    }
    Column {
        id: transferPanel
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: voiceModels.busy && !voiceModels.verifying
        spacing: Theme.paddingSmall
        Separator { width: parent.width; color: Theme.highlightColor }
        Label {
            x: Theme.horizontalPageMargin
            width: parent.width-2*x
            wrapMode: Text.Wrap
            text: page.activeVoice || qsTr("Neural voice")
            color: Theme.highlightColor
        }
        Label {
            x: Theme.horizontalPageMargin
            width: parent.width-2*x
            wrapMode: Text.Wrap
            text: voiceModels.installing ? voiceModels.status : qsTr("Downloading voice — %1%").arg(Math.floor(voiceModels.progress*100))
        }
        ProgressBar {
            width: parent.width
            visible: !voiceModels.installing
            minimumValue: 0
            maximumValue: 1
            value: voiceModels.progress
        }
        BusyIndicator {
            anchors.horizontalCenter: parent.horizontalCenter
            running: voiceModels.installing
            visible: running
            size: BusyIndicatorSize.Medium
        }
        Button {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("Cancel download")
            enabled: voiceModels.busy
            onClicked: voiceModels.cancel()
        }
        Item { width: 1; height: Theme.paddingMedium }
    }
}
