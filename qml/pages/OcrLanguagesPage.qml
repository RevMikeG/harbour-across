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
    property bool selectMode: false
    property var choose
    property string pendingCode: ""
    property string searchText: ""
    property var all: {var revision=ocr.revision;return ocr.filteredLanguages(page.searchText)}
    Connections { target: ocr; onChanged: {if(page.pendingCode&&!ocr.busy){var code=page.pendingCode;page.pendingCode="";if(ocr.installed(code)&&page.choose){page.choose(code);pageStack.pop()}}} }
    SilicaListView {
        anchors.fill: parent
        model: page.all
        header: Column {
            width: parent.width
            spacing: Theme.paddingSmall
            PageHeader { title: page.selectMode?qsTr("Choose recognition language"):qsTr("Recognition languages") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Download text recognition models separately from translation language packs. Recognition works offline after installation.") }
            SearchField { id: search; width: parent.width; placeholderText: qsTr("Search languages"); onTextChanged: page.searchText=text }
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
                Label { text: item.ready?(page.selectMode?qsTr("Installed · tap to select"):qsTr("Installed · model information")):(page.selectMode?qsTr("Tap to download and select"):qsTr("Tap to download")); color: Theme.secondaryColor; font.pixelSize: Theme.fontSizeSmall }
            }
            onClicked: if(!ocr.busy){
                if(page.selectMode){
                    if(ready){if(page.choose)page.choose(code);pageStack.pop()}
                    else{page.pendingCode=code;ocr.download(code)}
                }else if(ready){
                    pageStack.push(Qt.resolvedUrl("RecognitionModelInfoPage.qml"), {
                        engine: "tesseract", modelId: item.code, modelName: modelData.name
                    })
                }
                else ocr.download(code)
            }
            menu: ContextMenu {
                MenuItem {
                    text: qsTr("Model information")
                    onClicked: pageStack.push(Qt.resolvedUrl("RecognitionModelInfoPage.qml"), {
                        engine: "tesseract", modelId: item.code, modelName: modelData.name
                    })
                }
                MenuItem {
                    text: qsTr("Remove recognition language")
                    visible: item.ready && !page.selectMode
                    enabled: !ocr.busy
                    onClicked: {
                        var key=item.code
                        item.remorseAction(qsTr("Removing recognition language"),function(){ocr.remove(key)})
                    }
                }
            }
        }
        ViewPlaceholder { enabled: page.all.length===0; text: qsTr("No matching recognition languages"); hintText: qsTr("Try a different search") }
        VerticalScrollDecorator {}
    }
}
