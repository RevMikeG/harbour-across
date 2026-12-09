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

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Theme.paddingLarge

        Column {
            id: content

            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("Speech recognition")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor

                text: qsTr("Download an offline speech recognition model. Each model supports multiple languages without separate language downloads.")
            }

            Repeater {
                model: [
                    {
                        "code": "tiny",
                        "name": qsTr("Fast (Tiny)"),
                        "description": qsTr("Recommended for older devices and everyday use.")
                    },
                    {
                        "code": "base",
                        "name": qsTr("Balanced (Base)"),
                        "description": qsTr("Potentially improved recognition accuracy, with higher memory usage.")
                    }
                ]

                delegate: Column {
                    width: content.width
                    spacing: Theme.paddingMedium

                    property string modelId: modelData.code

                    property bool installed: {
                        var r = speechModels.revision
                        return speechModels.installed(modelId)
                    }

                    SectionHeader {
                        text: modelData.name
                    }

                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        wrapMode: Text.Wrap

                        text: speechModels.storage(modelId)
                              + " · "
                              + (installed
                                 ? qsTr("Installed")
                                 : qsTr("Not installed"))
                    }

                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        wrapMode: Text.Wrap
                        color: Theme.secondaryColor

                        text: modelData.description
                    }

                    Button {
                        anchors.horizontalCenter:
                            parent.horizontalCenter

                        enabled: !speechModels.busy
                                 && !speech.busy
                                 && (!installed
                                     || speechModels.selected !== modelId)

                        text: !installed
                            ? qsTr("Download")
                            : speechModels.selected === modelId
                                ? qsTr("Selected")
                                : qsTr("Use this model")

                        onClicked: {
                            if (installed)
                                speechModels.select(modelId)
                            else
                                speechModels.download(modelId)
                        }
                    }

                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: qsTr("Model information")
                        onClicked: pageStack.push(Qt.resolvedUrl("RecognitionModelInfoPage.qml"), {
                            engine: "whisper",
                            modelId: modelId,
                            modelName: modelData.name
                        })
                    }

                    Button {
                        anchors.horizontalCenter:
                            parent.horizontalCenter

                        visible: installed

                        enabled: !speechModels.busy
                                 && !speech.busy

                        text: qsTr("Remove model")

                        onClicked: remorse.execute(
                            qsTr("Removing speech model"),
                            function() {
                                speechModels.remove(modelId)
                            }
                        )

                        RemorsePopup {
                            id: remorse
                        }
                    }

                    ProgressBar {
                        width: parent.width
                        minimumValue: 0
                        maximumValue: 1

                        visible: speechModels.busy
                                 && speechModels.downloading === modelId

                        value: speechModels.progress

                        label: Math.round(value * 100) + "%"
                    }

                    Button {
                        anchors.horizontalCenter:
                            parent.horizontalCenter

                        visible: speechModels.busy
                                 && speechModels.downloading === modelId

                        text: qsTr("Cancel download")

                        onClicked: speechModels.cancel()
                    }
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap

                visible: speechModels.status.length > 0

                text: speechModels.status
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor

                text: qsTr("An internet connection is required only to download models. Speech recognition takes place entirely on your device.")
            }
        }

        VerticalScrollDecorator {}
    }
}
