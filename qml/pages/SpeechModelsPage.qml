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

                    ListItem {
                        id: modelRow
                        width: parent.width
                        contentHeight: modelDetails.height + 2*Theme.paddingMedium
                        enabled: !speechModels.busy && !speech.busy
                        onClicked: {
                            if (!installed) speechModels.download(modelId)
                            else if (speechModels.selected !== modelId) speechModels.select(modelId)
                        }
                        menu: ContextMenu {
                            MenuItem {
                                text: qsTr("Model information")
                                onClicked: pageStack.push(Qt.resolvedUrl("RecognitionModelInfoPage.qml"), {
                                    engine: "whisper", modelId: modelId, modelName: modelData.name
                                })
                            }
                            MenuItem {
                                text: qsTr("Remove model")
                                visible: installed
                                onClicked: modelRow.remorseAction(qsTr("Removing speech model"), function() {
                                    speechModels.remove(modelId)
                                })
                            }
                        }
                        Column {
                            id: modelDetails
                            x: Theme.horizontalPageMargin
                            y: Theme.paddingMedium
                            width: parent.width - 2*x
                            spacing: Theme.paddingSmall
                            Label {
                                width: parent.width
                                wrapMode: Text.Wrap
                                color: modelRow.highlighted || (installed && speechModels.selected === modelId) ? Theme.highlightColor : Theme.primaryColor
                                text: modelData.name
                            }
                            Label {
                                width: parent.width
                                wrapMode: Text.Wrap
                                font.pixelSize: Theme.fontSizeSmall
                                color: Theme.secondaryColor
                                text: speechModels.storage(modelId) + " · " + (!installed ? qsTr("Tap to download") : speechModels.selected === modelId ? qsTr("Selected") : qsTr("Installed — tap to select"))
                            }
                            Label {
                                width: parent.width
                                wrapMode: Text.Wrap
                                font.pixelSize: Theme.fontSizeSmall
                                color: Theme.secondaryColor
                                text: modelData.description
                            }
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
