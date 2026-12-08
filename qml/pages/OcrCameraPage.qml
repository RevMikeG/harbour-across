// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

import QtQuick 2.6
import Sailfish.Silica 1.0
import QtMultimedia 5.6
Page {
    id: page
    property var captured
    property string message: ""
    property bool taking: false
    Camera {
        id: camera
        captureMode: Camera.CaptureStillImage
        cameraState: page.status===PageStatus.Active?Camera.ActiveState:Camera.UnloadedState
        onError: {page.message=errorString;page.taking=false}
        imageCapture {
            onImageSaved: {
                page.taking=false
                if(page.captured)page.captured(path)
                pageStack.pop()
            }
            onCaptureFailed: {page.taking=false;page.message=message}
        }
    }
    Column {
        anchors.fill: parent
        spacing: Theme.paddingMedium
        PageHeader { title: qsTr("Photograph text") }
        VideoOutput { width: parent.width; height: parent.height*0.55; source: camera; fillMode: VideoOutput.PreserveAspectFit; autoOrientation: true }
        Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: page.message || qsTr("Hold the phone steady and keep the text in focus.") }
        Button {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("Capture")
            enabled: camera.imageCapture.ready&&!page.taking
            onClicked: {
                var path=ocr.capturePath()
                if(!path){page.message=qsTr("Cannot create temporary image");return}
                ocr.discardCapture()
                page.taking=true
                camera.imageCapture.captureToLocation(path)
            }
        }
        BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: page.taking; visible: running }
    }
}
