import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
    Column {
        width: parent.width
        spacing: Theme.paddingLarge
        PageHeader { title: qsTr("About Lingua") }
        Label { x: Theme.horizontalPageMargin; text: "Lingua 0.1.0 alpha 11c1"; font.pixelSize: Theme.fontSizeLarge }
        Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: qsTr("Native offline translation powered by Bergamot, Marian and CTranslate2. Your text stays on your device.") }
    }
}
