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
    property var modelInfo: catalogue.revision>=0 ? catalogue.universalModelInfo() : ({})
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height+Theme.paddingLarge
        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Universal language pack") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("M2M-100 · 100 languages · direct offline translation. Dedicated models take priority. Quality varies by language.") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: catalogue.universalInstalled ? qsTr("Installed · %1").arg(catalogue.universalStorage) : catalogue.universalPresent ? qsTr("Incomplete pack · remove before reinstalling") : qsTr("Not installed") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; visible: !catalogue.universalPresent; text: qsTr("Download from GitHub Releases. Approximately 440 MiB; Wi-Fi recommended. No account required.") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; visible: !catalogue.universalPresent; text: qsTr("Download universal pack"); enabled: !catalogue.busy&&!translator.busy; onClicked: {translator.unload();catalogue.downloadUniversal()} }
            TextSwitch { id: manual; visible: !catalogue.universalPresent; text: qsTr("Install from local file instead"); checked: false; enabled: !catalogue.busy }
            TextField { id: path; width: parent.width; visible: !catalogue.universalPresent&&manual.checked; enabled: !catalogue.busy; label: qsTr("Archive path"); placeholderText: qsTr("Path to downloaded archive"); inputMethodHints: Qt.ImhNoPredictiveText }
            TextField { id: checksum; width: parent.width; visible: !catalogue.universalPresent&&manual.checked; enabled: !catalogue.busy; label: qsTr("Archive SHA-256"); placeholderText: qsTr("64 hexadecimal characters"); inputMethodHints: Qt.ImhNoPredictiveText }
            Button { anchors.horizontalCenter: parent.horizontalCenter; visible: !catalogue.universalPresent&&manual.checked; text: qsTr("Install from file"); enabled: !catalogue.busy&&!translator.busy&&path.text.length>0&&/^[a-fA-F0-9]{64}$/.test(checksum.text.trim()); onClicked: { translator.unload(); catalogue.importUniversal(path.text.trim(),checksum.text.trim()) } }
            Button { anchors.horizontalCenter: parent.horizontalCenter; visible: catalogue.universalPresent; text: qsTr("Remove universal pack"); enabled: !catalogue.busy&&!translator.busy; onClicked: remorse.execute(qsTr("Removing universal pack"),function(){if(!catalogue.busy&&!translator.busy){translator.unload();translator.clear();catalogue.removeUniversal()}}) }
            SectionHeader { text: qsTr("Model licensing"); visible: catalogue.universalInstalled }
            DetailItem { label: qsTr("Provider"); value: page.modelInfo.provider || qsTr("Unverified"); visible: catalogue.universalInstalled }
            DetailItem { label: qsTr("Licence"); value: page.modelInfo.license || qsTr("Not established"); visible: catalogue.universalInstalled }
            DetailItem { label: qsTr("Verification"); visible: catalogue.universalInstalled; value: page.modelInfo.recovered ? qsTr("Verified installed files") : page.modelInfo.verified_at_installation ? qsTr("Verified at installation") : qsTr("Not yet verified") }
            DetailItem { label: qsTr("Package version"); visible: catalogue.universalInstalled && !!page.modelInfo.package_version; value: String(page.modelInfo.package_version || "") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; visible: catalogue.universalInstalled && !!page.modelInfo.attribution; text: page.modelInfo.attribution || "" }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Verify installed model"); visible: catalogue.universalInstalled && !page.modelInfo.license; enabled: !catalogue.busy&&!translator.busy; onClicked: catalogue.verifyUniversalAttribution() }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Upstream model and licence"); visible: catalogue.universalInstalled && !!page.modelInfo.license; onClicked: Qt.openUrlExternally("https://huggingface.co/facebook/m2m100_418M/tree/55c2e61bbf05dfb8d7abccdc3fae6fc8512fd636") }
            RemorsePopup { id: remorse }
            ProgressBar { width: parent.width; minimumValue: 0; maximumValue: 1; value: catalogue.progress; visible: catalogue.busy }
            Label { x: Theme.horizontalPageMargin; visible: catalogue.busy; text: Math.round(catalogue.progress*100)+"% "+catalogue.transfer }
            BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: catalogue.busy; visible: running; size: BusyIndicatorSize.Medium }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; text: catalogue.status }
        }
        VerticalScrollDecorator {}
    }
}
