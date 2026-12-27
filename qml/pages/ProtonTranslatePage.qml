// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.

import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.WebView 1.0

WebViewPage {
    id: page
    readonly property string serviceUrl: "https://translate.proton.me"
    function originFor(url) {
        var match = String(url).match(/^https?:\/\/[^/?#]+/i)
        return match ? match[0] : ""
    }

    Column {
        id: controls
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        spacing: Theme.paddingSmall

        Label {
            x: Theme.horizontalPageMargin
            width: parent.width - 2 * x
            text: qsTr("Proton Translate · Online")
            font.pixelSize: Theme.fontSizeSmall
            color: Theme.highlightColor
            horizontalAlignment: Text.AlignHCenter
        }
        Label {
            x: Theme.horizontalPageMargin
            width: parent.width - 2 * x
            text: page.originFor(browser.url) || qsTr("No web address")
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WrapAnywhere
        }
        Row {
            x: Theme.horizontalPageMargin
            width: parent.width - 2 * x
            spacing: Theme.paddingSmall
            Button {
                width: (parent.width - parent.spacing) / 2
                text: qsTr("Back to offline")
                onClicked: pageStack.pop()
            }
            Button {
                width: (parent.width - parent.spacing) / 2
                text: qsTr("Open in browser")
                onClicked: Qt.openUrlExternally(page.serviceUrl)
            }
        }
        ProgressBar {
            width: parent.width
            minimumValue: 0
            maximumValue: 100
            value: browser.loadProgress
            visible: browser.loading
        }
    }

    WebView {
        id: browser
        anchors.top: controls.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        url: page.serviceUrl
        privateMode: false
    }
}
