import QtQuick 2.6
import Sailfish.Silica 1.0
Page {
    id: page
    property var codes: ["en","de","fr"]
    property int sourceIndex: 0
    property int targetIndex: 1
    property bool modelReady: { var revision=catalogue.revision; return translator.available(codes[sourceIndex],codes[targetIndex]) }
    function resetResult() { translator.clear() }
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height + Theme.paddingLarge
        PullDownMenu {
            MenuItem { text: qsTr("About Lingua"); onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml")) }
            MenuItem { text: qsTr("Offline languages"); onClicked: pageStack.push(Qt.resolvedUrl("ModelsPage.qml")) }
            MenuItem { text: qsTr("Clear"); enabled: !translator.busy; onClicked: { source.text=""; translator.clear() } }
        }
        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Lingua") }
            Row {
                width: parent.width
                ComboBox {
                    width: (parent.width - swap.width)/2
                    label: qsTr("From")
                    currentIndex: page.sourceIndex
                    enabled: !translator.busy
                    menu: ContextMenu { MenuItem { text: qsTr("English") } MenuItem { text: qsTr("German") } MenuItem { text: qsTr("French") } }
                    onCurrentIndexChanged: { page.sourceIndex=currentIndex; page.resetResult() }
                }
                Button {
                    id: swap
                    width: Theme.itemSizeSmall
                    text: "⇄"
                    anchors.verticalCenter: parent.verticalCenter
                    enabled: !translator.busy
                    onClicked: { var old=page.sourceIndex; page.sourceIndex=page.targetIndex; page.targetIndex=old; page.resetResult() }
                }
                ComboBox {
                    width: (parent.width - swap.width)/2
                    label: qsTr("To")
                    currentIndex: page.targetIndex
                    enabled: !translator.busy
                    menu: ContextMenu { MenuItem { text: qsTr("English") } MenuItem { text: qsTr("German") } MenuItem { text: qsTr("French") } }
                    onCurrentIndexChanged: { page.targetIndex=currentIndex; page.resetResult() }
                }
            }
            SectionHeader { text: qsTr("Original text") }
            TextArea {
                id: source
                width: parent.width
                placeholderText: qsTr("Enter text to translate")
                label: qsTr("Original text")
                enabled: !translator.busy
                onTextChanged: page.resetResult()
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: Theme.paddingMedium
                Button { text: qsTr("Paste"); enabled: !translator.busy; onClicked: source.text=Clipboard.text }
                Button { text: qsTr("Clear"); enabled: !translator.busy; onClicked: source.text="" }
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: translator.busy ? qsTr("Cancel") : qsTr("Translate")
                enabled: translator.busy || (page.modelReady && source.text.trim().length>0)
                onClicked: { if(translator.busy) translator.cancel(); else { source.focus=false; translator.translate(source.text,page.codes[page.sourceIndex],page.codes[page.targetIndex]) } }
            }
            BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: translator.busy; visible: running; size: BusyIndicatorSize.Medium }
            SectionHeader { text: qsTr("Translation") }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                font.pixelSize: Theme.fontSizeLarge
                color: Theme.highlightColor
                text: translator.result || qsTr("Your translation will appear here")
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Copy translation")
                enabled: translator.result.length>0 && !translator.busy
                onClicked: Clipboard.text=translator.result
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
                text: translator.error || (page.modelReady ? qsTr("Translated on your device. No internet needed.") : qsTr("Offline model not installed for this direction."))
            }
        }
        VerticalScrollDecorator {}
    }
}
