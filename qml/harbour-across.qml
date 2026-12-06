import QtQuick 2.6
import Sailfish.Silica 1.0
import "pages"
ApplicationWindow {
    initialPage: Component { TranslatePage {} }
    cover: Component {
        CoverBackground {
            Column {
                anchors.centerIn: parent
                width: parent.width - 2*Theme.paddingMedium
                spacing: Theme.paddingMedium
                Label { text: "Across"; font.pixelSize: Theme.fontSizeLarge }
                Label { width: parent.width; wrapMode: Text.Wrap; text: translator.busy ? qsTr("Translating…") : qsTr("Offline translator"); color: Theme.secondaryColor }
            }
        }
    }
    allowedOrientations: Orientation.All
}
