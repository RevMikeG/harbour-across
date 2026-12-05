import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height+Theme.paddingLarge
        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Settings") }
            SectionHeader { text: qsTr("Translation") }
            TextSwitch { text: qsTr("Prefer universal model"); description: qsTr("Use M2M-100 when both languages are supported; otherwise use a dedicated model."); checked: translator.preferUniversal; enabled: !translator.busy && catalogue.universalInstalled; onCheckedChanged: if(checked!==translator.preferUniversal)translator.preferUniversal=checked }
            SectionHeader { text: qsTr("Speech") }
            ComboBox {
                width: parent.width
                label: qsTr("English voice")
                currentIndex: speech.englishVoice==="en-US"?1:0
                menu: ContextMenu { MenuItem { text: qsTr("British English") } MenuItem { text: qsTr("American English") } }
                onCurrentIndexChanged: if(currentIndex>=0)speech.englishVoice=currentIndex===1?"en-US":"en-GB"
            }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; text: qsTr("Offline speech is available in English, German, French, Spanish and Italian. Voices are included in the app.") }
            SectionHeader { text: qsTr("Image translation") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Manage recognition languages"); onClicked: pageStack.push(Qt.resolvedUrl("OcrLanguagesPage.qml")) }
            SectionHeader { text: qsTr("Privacy and history") }
            TextSwitch { text: qsTr("Save translation history"); description: qsTr("Keep the last 200 ordinary translations on this device. Off by default."); checked: historyStore.enabled; onCheckedChanged: if(checked!==historyStore.enabled)historyStore.enabled=checked }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Clear history, keep favourites"); onClicked: remorse.execute(qsTr("Clearing history"),function(){historyStore.clearHistory(false)}) }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Delete all saved translations"); onClicked: remorse.execute(qsTr("Deleting all translations"),function(){historyStore.clearHistory(true)}) }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; visible: historyStore.error.length>0; text: historyStore.error }
        }
        VerticalScrollDecorator {}
    }
    RemorsePopup { id: remorse }
}
