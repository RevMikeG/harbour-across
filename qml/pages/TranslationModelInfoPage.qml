// SPDX-License-Identifier: MPL-2.0

import QtQuick 2.6
import Sailfish.Silica 1.0

Page {
    id: page

    property var modelInfo: ({})
    property string fromCode: ""
    property string toCode: ""

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Theme.paddingLarge

        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader {
                title: qsTr("Translation model")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeLarge
                color: Theme.highlightColor
                text: catalogue.languageName(page.fromCode)
                    + " → "
                    + catalogue.languageName(page.toCode)
            }

            DetailItem {
                label: qsTr("Provider")
                value: page.modelInfo.linguaRepository || ""
            }

            DetailItem {
                label: qsTr("Model")
                value: page.modelInfo.shortName
                    || page.modelInfo.type || ""
            }

            SectionHeader {
                text: qsTr("Licensing")
            }

            DetailItem {
                label: qsTr("Licence")
                value: page.modelInfo.modelLicense
                    || qsTr("Not yet reviewed")
            }

            DetailItem {
                label: qsTr("Public download approval")
                value: page.modelInfo.modelApproved
                    ? qsTr("Approved")
                    : qsTr("Not approved")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor

                visible: !page.modelInfo.modelApproved

                text: qsTr("This model has not completed the licensing and distribution review required for public downloads.")
            }

            SectionHeader {
                text: qsTr("Attribution")
                visible: !!page.modelInfo.modelAttribution
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                visible: !!page.modelInfo.modelAttribution
                text: page.modelInfo.modelAttribution || ""
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Read licence")
                visible: !!page.modelInfo.modelApproved
                    && !!page.modelInfo.modelLicenseUrl
                    && page.modelInfo.modelLicenseUrl.indexOf("https://") === 0

                onClicked: Qt.openUrlExternally(
                    page.modelInfo.modelLicenseUrl
                )
            }

            SectionHeader {
                text: qsTr("Privacy")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                text: qsTr("Once installed, this translation model runs locally on your device. Your text is not sent to the model provider.")
            }
        }

        VerticalScrollDecorator {}
    }
}
