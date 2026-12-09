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

    property var voice: ({})
    property var information: {
        var revision = voiceModels.revision
        return voiceModels.voiceInformation(voice.id || "")
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Theme.paddingLarge

        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("Licence and attribution")
            }

            SectionHeader {
                text: qsTr("Voice")
            }

            DetailItem {
                label: qsTr("Name")
                value: page.voice.name || ""
            }

            DetailItem {
                label: qsTr("Language")
                value: voiceModels.localeName(
                    page.voice.locale || ""
                )
            }

            DetailItem {
                label: qsTr("Quality")
                value: page.voice.quality || ""
            }

            SectionHeader {
                text: qsTr("Licensing")
            }

            DetailItem {
                label: qsTr("Model licence")
                value: page.information.license || page.voice.license ||
                       qsTr("Not yet verified")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                visible: !page.information.license && !page.voice.license
                text: qsTr("The licensing review for this voice is incomplete. Its availability in a development build does not constitute approval for public distribution or commercial use.")
            }

            DetailItem {
                label: qsTr("Creator")
                visible: !!page.information.creator
                value: page.information.creator || ""
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                visible: !!page.information.qualification
                text: page.information.qualification || ""
            }
            DetailItem {
                label: qsTr("Public distribution")
                value: page.information.public_distribution_approved === true
                       ? qsTr("Approved identity") : qsTr("Not approved")
            }
            SectionHeader {
                text: qsTr("Installed file verification")
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                text: !page.information.installed ? qsTr("Not installed")
                      : page.information.verification === "recovered"
                        ? (page.information.public_distribution_approved === true
                           ? qsTr("Verified installed files") : qsTr("Verified private candidate files"))
                        : qsTr("Installed files not verified")
            }
            DetailItem {
                label: qsTr("Last verified")
                visible: !!page.information.verified_at
                value: page.information.verified_at || ""
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Verify installed voice")
                visible: page.information.canVerify === true
                enabled: !voiceModels.busy && !tts.busy
                onClicked: voiceModels.verifyVoice(page.voice.id)
            }
            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                running: voiceModels.verifying
                visible: running
                size: BusyIndicatorSize.Medium
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                text: voiceModels.status
            }
            SectionHeader {
                text: qsTr("Attribution")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                text: page.information.attribution && page.information.attribution.length > 0
                      ? page.information.attribution.join("\n\n")
                      : page.voice.attribution && page.voice.attribution.length > 0
                        ? page.voice.attribution.join("\n\n")
                      : qsTr("No verified attribution information is currently available.")
            }

            SectionHeader {
                text: qsTr("Source")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.WrapAnywhere
                visible: !!(page.information.source_revision || page.voice.source_revision)
                text: page.information.source_revision || page.voice.source_revision || ""
                color: Theme.secondaryColor
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                text: page.information.engine === "piper-vits" ? qsTr("Native Piper voice. Provenance describes the known identity, not unverified installed files.") : qsTr("Legacy neural voice; source identity may be unverified.")
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Upstream model repository")
                onClicked: Qt.openUrlExternally(
                    page.voice.id === "piper-sv_SE-nst-medium" ? "https://huggingface.co/KBLab/piper-tts-nst-swedish" : "https://github.com/k2-fsa/sherpa-onnx"
                )
            }

            SectionHeader {
                text: qsTr("Archive verification")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                text: qsTr("Across checks the downloaded archive against its expected SHA-256 checksum. This verifies file integrity, not licensing approval.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.WrapAnywhere
                font.pixelSize: Theme.fontSizeExtraSmall
                color: Theme.secondaryColor
                text: page.voice.sha256 || ""
            }
        }

        VerticalScrollDecorator {}
    }
}
