import QtQuick 2.6
import Sailfish.Silica 1.0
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
    function acceptImage(path) {
        page.imagePath=path
        recognised.text=""
        ocr.clear()
    }
    function openOptional(file,properties) {
        var component=Qt.createComponent(Qt.resolvedUrl(file))
        if(component.status===Component.Ready)pageStack.push(component,properties)
        else page.loadError=component.errorString()
    }
    property string loadError: ""
    Component.onDestruction: if(!ocr.busy)ocr.discardCapture()
    function chooseImage() {
        page.loadError=""
        pageStack.push(Qt.resolvedUrl("LocalImagePickerPage.qml"),{choose:function(path){page.acceptImage(path)}})
    }
    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height+Theme.paddingLarge
        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("Translate from image") }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Choose photograph or screenshot"); enabled: !ocr.busy; onClicked: page.chooseImage() }
            Button { anchors.horizontalCenter: parent.horizontalCenter; text: qsTr("Take photograph"); enabled: !ocr.busy; onClicked: {page.loadError="";page.openOptional("OcrCameraPage.qml",{captured:function(path){page.acceptImage(path)}})} }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; visible: page.loadError.length>0; text: page.loadError }
            Image { width: parent.width; height: Theme.itemSizeHuge*3; visible: page.imagePath.length>0; source: page.imagePath?ocr.localUrl(page.imagePath):""; cache: false; fillMode: Image.PreserveAspectFit; sourceSize.width: 1000; sourceSize.height: 1000; asynchronous: true }
            ValueButton {
                width: parent.width
                label: qsTr("Recognition language")
                value: {var revision=ocr.revision;var all=ocr.languages();for(var i=0;i<all.length;i++)if(all[i].code===page.language)return all[i].name+(ocr.installed(page.language)?"":" · "+qsTr("Not installed"));return qsTr("Choose or download language")}
                enabled: !ocr.busy
                onClicked: pageStack.push(Qt.resolvedUrl("OcrLanguagesPage.qml"),{selectMode:true,choose:function(code){page.language=code;recognised.text="";ocr.clear()}})
            }
            Label { x: Theme.horizontalPageMargin; width: parent.width-2*x; wrapMode: Text.Wrap; color: Theme.secondaryColor; visible: !page.language; text: qsTr("Recognition uses separate language packs. Choose a language above to download it once for offline use.") }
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
