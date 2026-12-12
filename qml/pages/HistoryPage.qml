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
    property var restoreEntry
    property bool favouritesOnly: false
    property var records: {var revision=historyStore.revision;return historyStore.entries(search.text.trim(),favouritesOnly)}
    SilicaListView {
        id: list
        anchors.fill: parent
        model: page.records
        PullDownMenu {
            MenuItem { text: qsTr("Delete all history and favourites"); enabled: historyStore.entries("",false).length>0; onClicked: confirm.execute(qsTr("Deleting all translations"),function(){historyStore.clearHistory(true)}) }
            MenuItem { text: qsTr("Clear history, keep favourites"); onClicked: confirm.execute(qsTr("Clearing history"),function(){historyStore.clearHistory(false)}) }
        }
        header: Column {
            width: parent.width
            spacing: Theme.paddingSmall
            PageHeader { title: qsTr("History and favourites") }
            TextSwitch {
                text: qsTr("Save translation history")
                description: qsTr("Keep the last 200 ordinary translations on this device. Off by default; favourites can still be saved manually.")
                checked: historyStore.enabled
                onCheckedChanged: if(checked!==historyStore.enabled)historyStore.enabled=checked
            }
            TextSwitch { text: qsTr("Show favourites only"); checked: page.favouritesOnly; onCheckedChanged: page.favouritesOnly=checked }
            SearchField { id: search; width: parent.width; placeholderText: qsTr("Search original or translated text") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; text: qsTr("%1 saved translations").arg(page.records.length) }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; visible: historyStore.error.length>0; text: historyStore.error }
        }
        delegate: ListItem {
            id: item
            property var entry: modelData
            contentHeight: details.height+2*Theme.paddingMedium
            menu: ContextMenu {
                MenuItem { text: item.entry.favourite?qsTr("Remove from favourites"):qsTr("Add to favourites"); onClicked: historyStore.toggleFavourite(item.entry.id) }
                MenuItem { text: qsTr("Copy original"); onClicked: Clipboard.text=item.entry.source }
                MenuItem { text: qsTr("Copy translation"); onClicked: Clipboard.text=item.entry.target }
                MenuItem { text: qsTr("Delete"); onClicked: {var key=item.entry.id;item.remorseAction(qsTr("Deleting translation"),function(){historyStore.remove(key)})} }
            }
            Column {
                id: details
                x: Theme.horizontalPageMargin
                y: Theme.paddingMedium
                width: parent.width-2*x
                spacing: Theme.paddingSmall
                Label { width: parent.width; color: Theme.secondaryColor; font.pixelSize: Theme.fontSizeSmall; truncationMode: TruncationMode.Fade; text: (item.entry.favourite?"★  ":"")+catalogue.languageName(item.entry.from)+" → "+catalogue.languageName(item.entry.to) }
                Label { width: parent.width; wrapMode: Text.Wrap; maximumLineCount: 3; truncationMode: TruncationMode.Elide; text: item.entry.source }
                Label { width: parent.width; wrapMode: Text.Wrap; maximumLineCount: 3; truncationMode: TruncationMode.Elide; color: Theme.highlightColor; text: item.entry.target }
                Label { width: parent.width; color: Theme.secondaryColor; font.pixelSize: Theme.fontSizeExtraSmall; text: Qt.formatDateTime(new Date(item.entry.date),Qt.DefaultLocaleShortDate)+" · "+item.entry.engine }
            }
            onClicked: if(page.restoreEntry){page.restoreEntry(item.entry);pageStack.pop()}
        }
        ViewPlaceholder { enabled: page.records.length===0; text: search.text.trim().length ? qsTr("No matching translations") : page.favouritesOnly ? qsTr("No favourites yet") : qsTr("No saved translations"); hintText: search.text.trim().length ? qsTr("Try another search") : qsTr("Save a favourite or enable history to get started") }
        VerticalScrollDecorator {}
    }
    RemorsePopup { id: confirm }
}
