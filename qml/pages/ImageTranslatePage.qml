import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0
Page {
    id: page
    property string originalLanguage: "en"
    property var useText
    property string imagePath: ""
    property string language: ""
    property bool recognising: false
    Component.onCompleted: {ocr.clear();language=ocr.preferred(originalLanguage)}
    Connections {
        target: ocr
        onChanged: {
            if(page.recognising&&!ocr.busy){page.recognising=false;recognised.text=ocr.text}
            if(!page.language||!ocr.installed(page.language))page.language=ocr.preferred(page.originalLanguage)
        }
    }
    function chooseImage() {
        var picker=pageStack.push(pickerComponent)
        picker.selectedContentPropertiesChanged.connect(function(){
            if(picker.selectedContentProperties.filePath){page.imagePath=picker.selectedContentProperties.filePath;recognised.text="";ocr.clear()}
        })
    }
    Component { id: pickerComponent; ImagePickerPage {} }
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height+Theme.paddingLarge
        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Translate from image") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Choose photograph or screenshot"); enabled: !ocr.busy; onClicked: page.chooseImage() }
            Image { width: parent.width; height: Theme.itemSizeHuge*3; visible: page.imagePath.length>0; source: page.imagePath?ocr.localUrl(page.imagePath):""; fillMode: Image.PreserveAspectFit; sourceSize.width: 1000; sourceSize.height: 1000; asynchronous: true }
            ValueButton {
                width: parent.width
                label: qsTr("Recognition language")
                value: {var revision=ocr.revision;var all=ocr.installedLanguages();for(var i=0;i<all.length;i++)if(all[i].code===page.language)return all[i].name;return qsTr("Choose language")}
                enabled: !ocr.busy
                onClicked: pageStack.push(Qt.resolvedUrl("LanguagePicker.qml"),{choices:ocr.installedLanguages(),selected:page.language,callback:function(code){page.language=code}})
            }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Manage recognition languages"); enabled: !ocr.busy; onClicked: pageStack.push(Qt.resolvedUrl("OcrLanguagesPage.qml")) }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Recognise text"); enabled: !ocr.busy&&page.imagePath.length>0&&page.language.length>0&&ocr.installed(page.language); onClicked: {page.recognising=true;recognised.text="";ocr.recognise(page.imagePath,page.language)} }
            BusyIndicator { anchors.horizontalCenter: parent.horizontalCenter; running: ocr.busy; visible: running; size: BusyIndicatorSize.Medium }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; text: ocr.status }
            SectionHeader { text: qsTr("Recognised text") }
            TextArea { id: recognised; width: parent.width; placeholderText: qsTr("Recognised text will appear here. You can edit it before translation."); enabled: !ocr.busy }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Use text for translation")
                enabled: !ocr.busy&&recognised.text.trim().length>0
                onClicked: {
                    var code=page.originalLanguage
                    var all=ocr.languages()
                    for(var i=0;i<all.length;i++)if(all[i].code===page.language){code=all[i].translationCode;break}
                    if(page.useText)page.useText(recognised.text,code)
                    pageStack.pop()
                }
            }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; text: qsTr("Images are processed locally and are not uploaded or copied into translation history.") }
        }
        VerticalScrollDecorator {}
    }
}
