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
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height+Theme.paddingLarge
        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Settings") }
            SectionHeader { text: qsTr("Translation") }
            BackgroundItem { width: parent.width; height: Theme.itemSizeMedium; enabled: !translator.busy; onClicked: pageStack.push(Qt.resolvedUrl("ManageLanguagesPage.qml")); Label { x: Theme.horizontalPageMargin; anchors.verticalCenter: parent.verticalCenter; text: qsTr("Manage languages") } }
            TextSwitch { text: qsTr("Prefer universal model"); description: qsTr("Use M2M-100 when both languages are supported; otherwise use a dedicated model."); checked: translator.preferUniversal; enabled: !translator.busy && catalogue.universalInstalled; onCheckedChanged: if(checked!==translator.preferUniversal)translator.preferUniversal=checked }
            SectionHeader { text: qsTr("Image translation") }
            BackgroundItem { width: parent.width; height: Theme.itemSizeMedium; onClicked: pageStack.push(Qt.resolvedUrl("OcrLanguagesPage.qml")); Label { x: Theme.horizontalPageMargin; anchors.verticalCenter: parent.verticalCenter; text: qsTr("Manage recognition languages") } }
            SectionHeader { text: qsTr("Speech") }
            Slider {
                width: parent.width

                enabled: !tts.busy

                minimumValue: 0.5
                maximumValue: 2.0
                stepSize: 0.1

                value: tts.speed

                label: qsTr("Speaking speed")

                valueText: value.toFixed(1) + "×"

                onReleased: tts.speed = value
            }

            BackgroundItem { width: parent.width; height: Theme.itemSizeMedium; enabled: !tts.busy; onClicked: pageStack.push(Qt.resolvedUrl("VoiceModelsPage.qml")); Label { x: Theme.horizontalPageMargin; anchors.verticalCenter: parent.verticalCenter; text: qsTr("Manage voices") } }
            BackgroundItem { width: parent.width; height: Theme.itemSizeMedium; enabled: !speech.busy; onClicked: pageStack.push(Qt.resolvedUrl("SpeechModelsPage.qml")); Label { x: Theme.horizontalPageMargin; anchors.verticalCenter: parent.verticalCenter; text: qsTr("Recognition models") } }
            SectionHeader { text: qsTr("Privacy and history") }
            TextSwitch { text: qsTr("Save translation history"); description: qsTr("Keep the last 200 ordinary translations on this device. Off by default."); checked: historyStore.enabled; onCheckedChanged: if(checked!==historyStore.enabled)historyStore.enabled=checked }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Clear history, keep favourites"); onClicked: remorse.execute(qsTr("Clearing history"),function(){historyStore.clearHistory(false)}) }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Delete all saved translations"); onClicked: remorse.execute(qsTr("Deleting all translations"),function(){historyStore.clearHistory(true)}) }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; visible: historyStore.error.length>0; text: historyStore.error }
            SectionHeader { text: qsTr("About") }
            BackgroundItem {
                width: parent.width
                height: Theme.itemSizeMedium
                onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml"))
                Label { x: Theme.horizontalPageMargin; anchors.verticalCenter: parent.verticalCenter; text: qsTr("About Across") }
            }
        }
        VerticalScrollDecorator {}
    }
    RemorsePopup { id: remorse }
}
