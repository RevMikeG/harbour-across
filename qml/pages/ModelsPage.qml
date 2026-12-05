import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
    id: page
    property string first: ""
    property string second: ""
    property var forward: ({})
    property var reverse: ({})
    Connections { target: catalogue; onCatalogueChanged: page.lookup() }
    function lookup() {
        forward=catalogue.find(first,second)
        reverse=catalogue.find(second,first)
    }
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height+Theme.paddingLarge
        PullDownMenu { MenuItem { text: qsTr("Installed models"); onClicked: pageStack.push(Qt.resolvedUrl("InstalledModelsPage.qml")) } MenuItem { text: qsTr("Refresh catalogue"); onClicked: catalogue.refresh() } }
        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Offline languages") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Refresh catalogue"); enabled: !catalogue.busy; onClicked: catalogue.refresh() }
            BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: catalogue.busy; visible: running; size: BusyIndicatorSize.Medium }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; text: catalogue.status }
            ComboBox {
                enabled: !catalogue.busy
                id: a
                width: parent.width
                label: qsTr("First language")
                menu: ContextMenu {
                    Repeater { model: catalogue.languages; MenuItem { text: modelData.name; onClicked: {page.first=modelData.code;page.lookup()} } }
                }
            }
            ComboBox {
                id: b
                width: parent.width
                label: qsTr("Second language")
                menu: ContextMenu {
                    Repeater { model: catalogue.languages; MenuItem { text: modelData.name; onClicked: {page.second=modelData.code;page.lookup()} } }
                }
            }
            SectionHeader { text: qsTr("Direct models") }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Download both directions")
                enabled: !catalogue.busy && !translator.busy && page.first!==page.second && (!!page.forward.url || !!page.reverse.url)
                onClicked: catalogue.downloadPair(page.first,page.second)
            }
            ProgressBar { width: parent.width; minimumValue: 0; maximumValue: 1; value: catalogue.progress; visible: catalogue.busy }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; visible: catalogue.busy && catalogue.progress > 0; text: Math.round(catalogue.progress*100)+"%  "+catalogue.transfer }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; text: !page.first||!page.second ? qsTr("Choose two languages") : page.first===page.second ? qsTr("Choose different languages") : page.first+" → "+page.second+": "+((catalogue.revision>=0 && catalogue.installed(page.first,page.second)) ? qsTr("Installed") : page.forward.url ? qsTr("Available") + " · " + (page.forward.linguaRepository || "TranslateLocally") : qsTr("Not available")) }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; visible: page.first!==page.second && page.first!=="" && page.second!==""; text: page.second+" → "+page.first+": "+((catalogue.revision>=0 && catalogue.installed(page.second,page.first)) ? qsTr("Installed") : page.reverse.url ? qsTr("Available") + " · " + (page.reverse.linguaRepository || "TranslateLocally") : qsTr("Not available")) }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; text: qsTr("Models from TranslateLocally, OPUS-MT and HPLT. Only missing direct models are downloaded. No intermediate languages are used.") }
        }
        VerticalScrollDecorator {}
    }
}
