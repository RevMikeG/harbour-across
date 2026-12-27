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
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Theme.paddingLarge
        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("About Across") }
            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Theme.itemSizeHuge
                height: width
                source: "/usr/share/icons/hicolor/172x172/apps/harbour-across.png"
                fillMode: Image.PreserveAspectFit
            }
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: "Across"; font.pixelSize: Theme.fontSizeExtraLarge }
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: "0.3.1"; color: Theme.secondaryColor }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter; text: qsTr("Native, offline-first translation for Sailfish OS with optional online translation.") }
            SectionHeader { text: qsTr("Translation") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Download dedicated language packs or the optional universal pack supporting 100 languages. Translate directly between supported languages using Bergamot / Marian and CTranslate2 / M2M-100.") }
            SectionHeader { text: qsTr("Image translation") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Photograph text or choose an existing image. Rotate, crop and optionally enhance contrast before recognising text using Tesseract and Leptonica. Download recognition languages separately and edit recognised text before translating.") }
            SectionHeader { text: qsTr("Offline speech") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Record speech using downloadable Whisper models and listen to original or translated text using downloadable neural voices. Speech recognition and synthesis run on your device.") }
            SectionHeader { text: qsTr("Privacy and history") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Offline translation, image recognition and speech processing take place on your device. The optional Proton Translate page is an independent online service: anything you enter there is submitted to Proton. Across never automatically sends your offline text or history to it. Its website may retain login cookies and other site data; sign out on Proton’s website to end your session. Automatic offline translation history is off by default. Favourites can be saved locally.") }
            SectionHeader { text: qsTr("Development") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Developed by Mike Green. Model availability and translation quality vary by language. Feedback and contributions are welcome.") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Project on GitHub"); onClicked: Qt.openUrlExternally("https://github.com/RevMikeG/harbour-across") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Report an issue"); onClicked: Qt.openUrlExternally("https://github.com/RevMikeG/harbour-across/issues") }
            SectionHeader { text: qsTr("Software licensing") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                text: qsTr("Original Across source code is licensed under MPL-2.0. The neural speech engine incorporates eSpeak NG under GPL-3.0-or-later. GPL-covered components are subject to GPLv3 requirements. Third-party components retain their respective licences. Launcher artwork uses CC BY 3.0. See the bundled licence notices and project source information.")
            }


            SectionHeader { text: qsTr("Downloadable models") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                text: qsTr("Translation, image recognition, speech recognition and neural voice models have their own licensing terms. A model being available for download does not mean it is licensed for every use.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width-2*x
                wrapMode: Text.Wrap
                text: qsTr("Press and hold a neural voice and select Licence and attribution to view its available licensing information.")
            }

            SectionHeader { text: qsTr("Open source acknowledgements") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Thanks to the Sailfish OS community and the developers of Bergamot, Marian, CTranslate2, SentencePiece, M2M-100, Tesseract, Leptonica, Whisper, Sherpa-ONNX, ONNX Runtime, Piper and eSpeak NG, and the TranslateLocally, OPUS-MT, HPLT and Mozilla model projects. Across’s original code is licensed under MPL-2.0. Upstream libraries and models have their own licences.") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Source and licence information"); onClicked: Qt.openUrlExternally("https://github.com/RevMikeG/harbour-across#licence-and-acknowledgements") }
        }
        VerticalScrollDecorator {}
    }
}
