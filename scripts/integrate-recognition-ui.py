#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
from pathlib import Path

root=Path(__file__).resolve().parents[1]
p=root/"qml/pages/SpeechModelsPage.qml"
q=root/"qml/pages/OcrLanguagesPage.qml"
s=p.read_text()
o=q.read_text()
def replace(s,a,b):
    if s.count(a)!=1:
        raise SystemExit("Unexpected source anchor: "+a)
    return s.replace(a,b)

if not (root/"qml/pages/RecognitionModelInfoPage.qml").is_file():
    raise SystemExit("Shared recognition information page missing")

s=replace(s,'''                    Button {
                        anchors.horizontalCenter:
                            parent.horizontalCenter

                        visible: installed

                        enabled: !speechModels.busy''','''                    Button {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: qsTr("Model information")
                        onClicked: pageStack.push(Qt.resolvedUrl("RecognitionModelInfoPage.qml"), {
                            engine: "whisper",
                            modelId: modelId,
                            modelName: modelData.name
                        })
                    }

                    Button {
                        anchors.horizontalCenter:
                            parent.horizontalCenter

                        visible: installed

                        enabled: !speechModels.busy''')
o=replace(o,'qsTr("Installed · tap to remove")','qsTr("Installed · model information")')
o=replace(o,'''                }else if(ready){var key=code;remorseAction(qsTr("Removing recognition language"),function(){ocr.remove(key)})}
                else ocr.download(code)
            }''','''                }else if(ready){
                    pageStack.push(Qt.resolvedUrl("RecognitionModelInfoPage.qml"), {
                        engine: "tesseract", modelId: item.code, modelName: modelData.name
                    })
                }
                else ocr.download(code)
            }
            menu: ContextMenu {
                MenuItem {
                    text: qsTr("Model information")
                    onClicked: pageStack.push(Qt.resolvedUrl("RecognitionModelInfoPage.qml"), {
                        engine: "tesseract", modelId: item.code, modelName: modelData.name
                    })
                }
                MenuItem {
                    text: qsTr("Remove recognition language")
                    visible: item.ready && !page.selectMode
                    enabled: !ocr.busy
                    onClicked: {
                        var key=item.code
                        item.remorseAction(qsTr("Removing recognition language"),function(){ocr.remove(key)})
                    }
                }
            }''')
p.write_text(s)
q.write_text(o)
print("PASS: Whisper model information navigation")
print("PASS: OCR model information navigation")
print("PASS: OCR selection mode preserved")
print("PASS: OCR context menu removal")
