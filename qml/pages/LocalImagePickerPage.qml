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
    property var choose
    property string folder: ocr.picturesDirectory()
    SilicaListView {
        anchors.fill: parent
        model: ocr.imageFiles(page.folder)
        header: Column {
            width: parent.width
            PageHeader { title: qsTr("Choose image") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: page.folder; color: Theme.secondaryColor }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Parent folder"); visible: page.folder!==ocr.picturesDirectory(); onClicked: page.folder=page.folder.substring(0,page.folder.lastIndexOf("/")) }
        }
        delegate: ListItem {
            id: item
            contentHeight: Theme.itemSizeLarge
            Row {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                anchors.verticalCenter: parent.verticalCenter
                spacing: Theme.paddingMedium
                Image { width: Theme.itemSizeMedium; height: width; source: modelData.folder?"":ocr.localUrl(modelData.path); sourceSize.width: 140; sourceSize.height: 140; fillMode: Image.PreserveAspectFit; asynchronous: true; visible: !modelData.folder }
                Label { width: parent.width-(modelData.folder?0:Theme.itemSizeMedium+Theme.paddingMedium); anchors.verticalCenter: parent.verticalCenter; truncationMode: TruncationMode.Fade; text: (modelData.folder?"›  ":"")+modelData.name }
            }
            onClicked: {if(modelData.folder)page.folder=modelData.path;else if(page.choose){page.choose(modelData.path);pageStack.pop()}}
        }
        ViewPlaceholder { enabled: count===0; text: qsTr("No images in this folder"); hintText: qsTr("Check Pictures permission or choose another folder") }
        VerticalScrollDecorator {}
    }
}
