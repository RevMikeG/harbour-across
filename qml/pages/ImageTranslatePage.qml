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
    property string originalLanguage: "en"
    property var useText
    property string imagePath: ""
    property string language: ""
    property bool recognising: false
    property int angle: 0
    property real cropLeft: 0
    property real cropTop: 0
    property real cropRight: 1
    property real cropBottom: 1
    property bool enhance: false
    function resetCrop(){cropLeft=0;cropTop=0;cropRight=1;cropBottom=1}
    function invalidate(){recognised.text="";ocr.clear()}
    function rotateBy(delta){angle=(angle+delta+360)%360;resetCrop();invalidate()}
    Component.onCompleted: {ocr.clear();language=ocr.preferred(originalLanguage)}
    Connections {
        target: ocr
        onChanged: {
            if(page.recognising&&!ocr.busy){page.recognising=false;recognised.text=ocr.text}
            if(!page.language||!ocr.installed(page.language))page.language=ocr.preferred(page.originalLanguage)
        }
    }
    function acceptImage(path) {
        if(page.imagePath!==path && path!==ocr.capturePath())ocr.discardCapture()
        page.imagePath=""
        page.angle=0;page.resetCrop()
        page.imagePath=path
        recognised.text=""
        ocr.clear()
    }
    function openOptional(file,properties) {
        var component=Qt.createComponent(Qt.resolvedUrl(file))
        if(component.status===Component.Ready)pageStack.push(component,properties)
        else page.loadError=component.errorString()
    }
    property string loadError: ""
    Component.onDestruction: ocr.discardCapture()
    function chooseImage() {
        page.loadError=""
        pageStack.push(Qt.resolvedUrl("LocalImagePickerPage.qml"),{choose:function(path){page.acceptImage(path)}})
    }
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height+Theme.paddingLarge
        PullDownMenu {
            MenuItem { text: qsTr("Manage recognition languages"); enabled: !ocr.busy; onClicked: pageStack.push(Qt.resolvedUrl("OcrLanguagesPage.qml")) }
        }
        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Translate from image") }
            Row {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                spacing: Theme.paddingSmall
                Button {
                    width: (parent.width-parent.spacing)/2
                    text: qsTr("Choose image")
                    enabled: !ocr.busy
                    onClicked: page.chooseImage()
                }
                Button {
                    width: (parent.width-parent.spacing)/2
                    text: qsTr("Camera")
                    enabled: !ocr.busy
                    onClicked: {page.loadError="";page.openOptional("OcrCameraPage.qml",{captured:function(path){page.acceptImage(path)}})}
                }
            }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; visible: page.loadError.length>0; text: page.loadError }
            Item {
                id: preview
                width: parent.width
                height: visible?Theme.itemSizeHuge*3:0
                visible: page.imagePath.length>0
                property bool sideways: page.angle%180!==0
                property real displayedWidth: sideways?photo.paintedHeight:photo.paintedWidth
                property real displayedHeight: sideways?photo.paintedWidth:photo.paintedHeight
                Image {
                    id: photo
                    anchors.centerIn: parent
                    width: preview.sideways?preview.height:preview.width
                    height: preview.sideways?preview.width:preview.height
                    rotation: page.angle
                    source: page.imagePath?ocr.localUrl(page.imagePath):""
                    cache: false; fillMode: Image.PreserveAspectFit
                    sourceSize.width: 1200; sourceSize.height: 1200
                    asynchronous: true
                }
                Item {
                    id: cropArea
                    anchors.centerIn: parent
                    width: preview.displayedWidth; height: preview.displayedHeight
                    visible: photo.status===Image.Ready
                    Rectangle { color: "#88000000"; x: 0; y: 0; width: parent.width; height: page.cropTop*parent.height }
                    Rectangle { color: "#88000000"; x: 0; y: page.cropBottom*parent.height; width: parent.width; height: parent.height-y }
                    Rectangle { color: "#88000000"; x: 0; y: page.cropTop*parent.height; width: page.cropLeft*parent.width; height: (page.cropBottom-page.cropTop)*parent.height }
                    Rectangle { color: "#88000000"; x: page.cropRight*parent.width; y: page.cropTop*parent.height; width: parent.width-x; height: (page.cropBottom-page.cropTop)*parent.height }
                    Rectangle {
                        x: page.cropLeft*parent.width; y: page.cropTop*parent.height
                        width: (page.cropRight-page.cropLeft)*parent.width
                        height: (page.cropBottom-page.cropTop)*parent.height
                        color: "transparent"; border.color: Theme.highlightColor; border.width: 2
                    }
                    MouseArea {
                        anchors.fill: parent; enabled: !ocr.busy
                        property real startX: 0
                        property real startY: 0
                        onPressed: {startX=Math.max(0,Math.min(1,mouse.x/width));startY=Math.max(0,Math.min(1,mouse.y/height))}
                        onPositionChanged: if(pressed){
                            var x=Math.max(0,Math.min(1,mouse.x/width))
                            var y=Math.max(0,Math.min(1,mouse.y/height))
                            page.cropLeft=Math.min(startX,x);page.cropRight=Math.max(startX,x)
                            page.cropTop=Math.min(startY,y);page.cropBottom=Math.max(startY,y)
                        }
                        onReleased: {
                            if(page.cropRight-page.cropLeft<0.02||page.cropBottom-page.cropTop<0.02)page.resetCrop()
                            page.invalidate()
                        }
                    }
                }
            }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; visible: preview.visible; text: qsTr("Drag over the image to select text, or recognise the whole image.") }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter; spacing: Theme.paddingSmall; visible: preview.visible
                Button { text: "↶"; enabled: !ocr.busy; onClicked: page.rotateBy(-90) }
                Button { text: qsTr("Reset crop"); enabled: !ocr.busy; onClicked: {page.resetCrop();page.invalidate()} }
                Button { text: "↷"; enabled: !ocr.busy; onClicked: page.rotateBy(90) }
            }
            TextSwitch { text: qsTr("Enhance contrast"); description: qsTr("Try this for faded text or low contrast."); checked: page.enhance; visible: preview.visible; enabled: !ocr.busy; onCheckedChanged: {page.enhance=checked;page.invalidate()} }
            ValueButton {
                width: parent.width
                label: qsTr("Recognition language")
                value: {var revision=ocr.revision;var all=ocr.languages();for(var i=0;i<all.length;i++)if(all[i].code===page.language)return all[i].name+(ocr.installed(page.language)?"":" · "+qsTr("Not installed"));return qsTr("Choose or download language")}
                enabled: !ocr.busy
                onClicked: pageStack.push(Qt.resolvedUrl("OcrLanguagesPage.qml"),{selectMode:true,choose:function(code){page.language=code;recognised.text="";ocr.clear()}})
            }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; visible: !page.language; text: qsTr("Recognition uses separate language packs. Choose a language above to download it once for offline use.") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Recognise text"); enabled: !ocr.busy&&page.imagePath.length>0&&page.language.length>0&&ocr.installed(page.language); onClicked: {page.recognising=true;recognised.text="";ocr.recognise(page.imagePath,page.language,page.angle,page.cropLeft,page.cropTop,page.cropRight,page.cropBottom,page.enhance)} }
            BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: ocr.busy; visible: running; size: BusyIndicatorSize.Medium }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; text: ocr.status }
            SectionHeader { text: qsTr("Recognised text") }
            TextArea { id: recognised; width: parent.width; placeholderText: qsTr("Recognised text will appear here. You can edit it before translation."); enabled: !ocr.busy }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Use text for translation")
                enabled: !ocr.busy&&recognised.text.trim().length>0
                onClicked: {
                    var code=page.originalLanguage
                    var all=ocr.languages()
                    for(var i=0;i<all.length;i++)if(all[i].code===page.language){code=all[i].translationCode;break}
                    if(page.useText)page.useText(recognised.text,code)
                    pageStack.pop()
                }
            }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; text: qsTr("Images are processed locally and are not uploaded or copied into translation history.") }
        }
        VerticalScrollDecorator {}
    }
}
