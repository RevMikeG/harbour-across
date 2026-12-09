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
    property string first: ""
    property string second: ""
    property var forward: ({})
    property var reverse: ({})
    property var secondChoices: []
    Connections { target: catalogue; onCatalogueChanged: page.updateChoices() }
    Component.onCompleted: updateChoices()
    function updateChoices() {
        secondChoices=catalogue.partners(first)
        var keep=false
        for(var i=0;i<secondChoices.length;i++) {
            if(secondChoices[i].code===second) { keep=true; break }
        }
        if(!keep) second=""
        lookup()
    }
    function lookup() {
        forward=catalogue.find(first,second)
        reverse=catalogue.find(second,first)
    }
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height+Theme.paddingLarge
        PullDownMenu { MenuItem { text: qsTr("Installed language packs"); onClicked: pageStack.push(Qt.resolvedUrl("InstalledModelsPage.qml")) } MenuItem { text: qsTr("Refresh catalogue"); onClicked: catalogue.refresh() } }
        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Download language packs") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Refresh catalogue"); enabled: !catalogue.busy; onClicked: catalogue.refresh() }
            BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: catalogue.busy; visible: running; size: BusyIndicatorSize.Medium }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; text: catalogue.status }
            ValueButton {
                width: parent.width
                label: qsTr("First language")
                value: page.first ? catalogue.languageName(page.first) : qsTr("Choose language")
                enabled: !catalogue.busy && catalogue.languages.length>0
                onClicked: pageStack.push(Qt.resolvedUrl("LanguagePicker.qml"), {
                    selected: page.first, choices: catalogue.languages,
                    callback: function(code) { page.first=code; page.updateChoices() }
                })
            }
            ValueButton {
                width: parent.width
                label: qsTr("Second language")
                value: page.second ? catalogue.languageName(page.second) : qsTr("Choose language")
                enabled: !catalogue.busy && page.first!=="" && page.secondChoices.length>0
                onClicked: pageStack.push(Qt.resolvedUrl("LanguagePicker.qml"), {
                    selected: page.second, choices: page.secondChoices,
                    callback: function(code) { page.second=code; page.lookup() }
                })
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                visible: page.first!==""
                text: page.secondChoices.length>0
                    ? qsTr("%1 compatible languages").arg(page.secondChoices.length)
                    : qsTr("No direct models available for this language")
            }
            SectionHeader { text: qsTr("Direct models") }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Download both directions")
                enabled: !catalogue.busy && !translator.busy && page.first!=="" && page.second!=="" && page.first!==page.second && ((!!page.forward.url && !catalogue.installed(page.first,page.second)) || (!!page.reverse.url && !catalogue.installed(page.second,page.first))) && catalogue.revision>=0
                onClicked: catalogue.downloadPair(page.first,page.second)
            }
            ProgressBar { width: parent.width; minimumValue: 0; maximumValue: 1; value: catalogue.progress; visible: catalogue.busy }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; visible: catalogue.busy && catalogue.progress > 0; text: Math.round(catalogue.progress*100)+"%  "+catalogue.transfer }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: !page.first||!page.second ? qsTr("Choose two languages") : page.first===page.second ? qsTr("Choose different languages") : page.first+" → "+page.second+": "+((catalogue.revision>=0 && catalogue.installed(page.first,page.second)) ? qsTr("Installed") : page.forward.url ? qsTr("Available") + " · " + (page.forward.linguaRepository || "TranslateLocally") : qsTr("Not available")) }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; visible: page.first!==page.second && page.first!=="" && page.second!==""; text: page.second+" → "+page.first+": "+((catalogue.revision>=0 && catalogue.installed(page.second,page.first)) ? qsTr("Installed") : page.reverse.url ? qsTr("Available") + " · " + (page.reverse.linguaRepository || "TranslateLocally") : qsTr("Not available")) }
            ValueButton {
                width: parent.width
                visible: !!page.forward.url

                label: catalogue.languageName(page.first)
                    + " → "
                    + catalogue.languageName(page.second)

                value: page.forward.modelLicense
                    || qsTr("Model information")

                onClicked: pageStack.push(
                    Qt.resolvedUrl("TranslationModelInfoPage.qml"),
                    {
                        modelInfo: page.forward,
                        fromCode: page.first,
                        toCode: page.second
                    }
                )
            }

            ValueButton {
                width: parent.width
                visible: !!page.reverse.url

                label: catalogue.languageName(page.second)
                    + " → "
                    + catalogue.languageName(page.first)

                value: page.reverse.modelLicense
                    || qsTr("Model information")

                onClicked: pageStack.push(
                    Qt.resolvedUrl("TranslationModelInfoPage.qml"),
                    {
                        modelInfo: page.reverse,
                        fromCode: page.second,
                        toCode: page.first
                    }
                )
            }

            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; text: qsTr("Models from TranslateLocally, OPUS-MT, HPLT and Mozilla. Only missing direct models are downloaded. No intermediate languages are used.") }
        }
        VerticalScrollDecorator {}
    }
}
