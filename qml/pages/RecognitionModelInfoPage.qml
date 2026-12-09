// SPDX-License-Identifier: MPL-2.0
import QtQuick 2.6
import Sailfish.Silica 1.0

Page {
    id: page
    property string engine
    property string modelId
    property string modelName
    property var manager: engine === "whisper" ? speechModels : ocr
    property var information: {
        var revision = manager.revision
        return manager.modelInformation(modelId)
    }
    property bool canVerify: information.installed && !manager.busy
                             && (engine !== "whisper" || !speech.busy)

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Theme.paddingLarge

        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader { title: page.modelName }

            DetailItem {
                label: qsTr("Provider")
                value: page.information.provider || ""
            }
            DetailItem {
                label: qsTr("Licence")
                value: page.information.license || ""
            }
            DetailItem {
                label: qsTr("Size")
                value: (Number(page.information.size || 0) / 1000000).toFixed(1) + " MB"
            }
            DetailItem {
                label: qsTr("Status")
                value: !page.information.installed ? qsTr("Available to download")
                       : page.information.verification === "installation" ? qsTr("Verified at installation")
                       : page.information.verification === "recovered" ? qsTr("Verified installed file")
                       : qsTr("Installed · not verified")
            }

            SectionHeader { text: qsTr("Attribution") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                text: page.information.attribution || ""
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                visible: page.information.installed && !page.information.verification
                text: qsTr("The information above describes the approved download. Verify the installed file to confirm its identity.")
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: page.information.installed === true
                enabled: page.canVerify
                text: qsTr("Verify installed model")
                onClicked: page.manager.verifyModel(page.modelId)
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                text: page.manager.status
                visible: text.length > 0
                color: Theme.secondaryColor
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                visible: !!page.information.verified_at
                text: qsTr("Last verified: %1").arg(page.information.verified_at || "")
                color: Theme.secondaryColor
            }

            SectionHeader { text: qsTr("Source and identity") }

            Repeater {
                model: [
                    { label: qsTr("Repository"), value: page.information.repository || "" },
                    { label: qsTr("Revision"), value: page.information.revision || "" },
                    { label: qsTr("SHA-256"), value: page.information.sha256 || "" }
                ]
                delegate: Column {
                    width: content.width
                    spacing: Theme.paddingSmall
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        text: modelData.label
                        color: Theme.secondaryColor
                    }
                    Label {
                        x: Theme.horizontalPageMargin
                        width: parent.width - 2*x
                        wrapMode: Text.WrapAnywhere
                        text: modelData.value
                        font.pixelSize: Theme.fontSizeSmall
                    }
                }
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Read upstream licence")
                enabled: !!page.information.license_url
                onClicked: Qt.openUrlExternally(page.information.license_url)
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                text: qsTr("Model identity and attribution are available offline. Opening the upstream licence requires an internet connection.")
            }
        }
        VerticalScrollDecorator {}
    }
}
