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
            spacing: Theme.paddingSmall
            PageHeader { title: qsTr("Manage languages") }
            SectionHeader { text: qsTr("Translation") }
            BackgroundItem {
                width: parent.width; height: Math.max(Theme.itemSizeLarge, details1.height + 2*Theme.paddingMedium)
                Column { id: details1; x: Theme.horizontalPageMargin; width: parent.width-2*x; anchors.verticalCenter: parent.verticalCenter
                    Label { text: qsTr("Download language packs") }
                    Label { width: parent.width; wrapMode: Text.Wrap; color: Theme.secondaryColor; font.pixelSize: Theme.fontSizeSmall; text: qsTr("Choose two languages and download their direct translation models.") }
                }
                onClicked: pageStack.push(Qt.resolvedUrl("ModelsPage.qml"))
            }
            BackgroundItem {
                width: parent.width; height: Math.max(Theme.itemSizeLarge, details2.height + 2*Theme.paddingMedium)
                Column { id: details2; x: Theme.horizontalPageMargin; width: parent.width-2*x; anchors.verticalCenter: parent.verticalCenter
                    Label { text: qsTr("Universal language pack") }
                    Label { width: parent.width; wrapMode: Text.Wrap; color: Theme.secondaryColor; font.pixelSize: Theme.fontSizeSmall; text: qsTr("One optional model supporting 100 languages.") }
                }
                onClicked: pageStack.push(Qt.resolvedUrl("UniversalPage.qml"))
            }
            BackgroundItem {
                width: parent.width; height: Math.max(Theme.itemSizeLarge, details3.height + 2*Theme.paddingMedium)
                Column { id: details3; x: Theme.horizontalPageMargin; width: parent.width-2*x; anchors.verticalCenter: parent.verticalCenter
                    Label { text: qsTr("Installed language packs") }
                    Label { width: parent.width; wrapMode: Text.Wrap; color: Theme.secondaryColor; font.pixelSize: Theme.fontSizeSmall; text: qsTr("Review and remove individual downloaded translation models.") }
                }
                onClicked: pageStack.push(Qt.resolvedUrl("InstalledModelsPage.qml"))
            }
            SectionHeader { text: qsTr("Image translation") }
            BackgroundItem { width: parent.width; height: Theme.itemSizeLarge; Label { x: Theme.horizontalPageMargin; anchors.verticalCenter: parent.verticalCenter; text: qsTr("Recognition languages") } onClicked: pageStack.push(Qt.resolvedUrl("OcrLanguagesPage.qml")) }
        }
        VerticalScrollDecorator {}
    }
}
