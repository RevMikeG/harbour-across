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
            PageHeader { title: qsTr("About Lingua") }
            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Theme.itemSizeHuge
                height: width
                source: "/usr/share/icons/hicolor/172x172/apps/harbour-lingua.png"
                fillMode: Image.PreserveAspectFit
            }
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: "Lingua"; font.pixelSize: Theme.fontSizeExtraLarge }
            Label { anchors.horizontalCenter: parent.horizontalCenter; text: "0.1.0 · Alpha12a"; color: Theme.secondaryColor }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignHCenter; text: qsTr("Native, private, offline translation for Sailfish OS.") }
            SectionHeader { text: qsTr("Translation") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Download dedicated language packs or the optional universal pack supporting 100 languages. Translate directly between supported languages using Bergamot / Marian and CTranslate2 / M2M-100.") }
            SectionHeader { text: qsTr("Image translation") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Photograph text or choose an existing image. Rotate, crop and optionally enhance contrast before recognising text using Tesseract and Leptonica. Download recognition languages separately and edit recognised text before translating.") }
            SectionHeader { text: qsTr("Offline speech") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Listen to original and translated text using bundled PicoTTS voices in English, German, French, Spanish and Italian. No internet connection is needed.") }
            SectionHeader { text: qsTr("Privacy and history") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Translation and image recognition take place on your device. Internet access is used to download catalogues and models, not to upload your text or photographs. Automatic translation history is off by default. Favourites can be saved locally.") }
            SectionHeader { text: qsTr("Development") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Developed by Mike Green. Lingua is currently alpha software. Model availability and translation quality vary by language. Feedback and contributions are welcome.") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Project on GitHub"); onClicked: Qt.openUrlExternally("https://github.com/RevMikeG/harbour-lingua") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Report an issue"); onClicked: Qt.openUrlExternally("https://github.com/RevMikeG/harbour-lingua/issues") }
            SectionHeader { text: qsTr("Open source acknowledgements") }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Thanks to the Sailfish OS community and the developers of Bergamot, Marian, CTranslate2, SentencePiece, M2M-100, Tesseract, Leptonica and PicoTTS, and the TranslateLocally, OPUS-MT, HPLT and Mozilla model projects. Upstream libraries and models have their own licences.") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Source and licence information"); onClicked: Qt.openUrlExternally("https://github.com/RevMikeG/harbour-lingua#licence-and-acknowledgements") }
        }
        VerticalScrollDecorator {}
    }
}
