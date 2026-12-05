import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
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
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; visible: !catalogue.universalPresent; text: qsTr("Experimental release: copy a trusted M2M-100 archive to your phone and enter its verified SHA-256. Public downloads are not yet available.") }
            TextField { id: path; width: parent.width; visible: !catalogue.universalPresent; enabled: !catalogue.busy; label: qsTr("Archive path"); placeholderText: "/home/defaultuser/lingua-ct2-test/m2m100-418m-int8.tar.gz"; inputMethodHints: Qt.ImhNoPredictiveText }
            TextField { id: checksum; width: parent.width; visible: !catalogue.universalPresent; enabled: !catalogue.busy; label: qsTr("Archive SHA-256"); placeholderText: qsTr("64 hexadecimal characters"); inputMethodHints: Qt.ImhNoPredictiveText }
            Button { anchors.horizontalCenter: parent.horizontalCenter; visible: !catalogue.universalPresent; text: qsTr("Install from file"); enabled: !catalogue.busy&&!translator.busy&&path.text.length>0&&/^[a-fA-F0-9]{64}$/.test(checksum.text.trim()); onClicked: { translator.unload(); catalogue.importUniversal(path.text.trim(),checksum.text.trim()) } }
            Button { anchors.horizontalCenter: parent.horizontalCenter; visible: catalogue.universalPresent; text: qsTr("Remove universal pack"); enabled: !catalogue.busy&&!translator.busy; onClicked: remorse.execute(qsTr("Removing universal pack"),function(){if(!catalogue.busy&&!translator.busy){translator.unload();translator.clear();catalogue.removeUniversal()}}) }
            RemorsePopup { id: remorse }
            BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: catalogue.busy; visible: running; size: BusyIndicatorSize.Medium }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; text: catalogue.status }
        }
        VerticalScrollDecorator {}
    }
}
