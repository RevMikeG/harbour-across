#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
def edit(path, changes):
    p = ROOT / path
    s = p.read_text()
    for old, new in changes:
        if s.count(old) != 1:
            raise SystemExit("Unexpected source in " + path + ": " + old[:90])
        s = s.replace(old, new, 1)
    return p, s

manager = edit("app/voicemodels.h", [
    ('#include "voiceapproval.h"', '#include "voiceapproval.h"\n#include "voiceattribution.h"'),
    ('    Q_PROPERTY(bool installing READ installing NOTIFY changed)', '    Q_PROPERTY(bool installing READ installing NOTIFY changed)\n    Q_PROPERTY(bool verifying READ verifying NOTIFY changed)'),
    ('                this,&VoiceModels::installationFinished);', '''                this,&VoiceModels::installationFinished);
        connect(&verificationWatcher,&QFutureWatcher<QString>::finished,this,[this](){
            const QString error=verificationWatcher.result();
            verificationActive=false;
            message=error.isEmpty() ? QStringLiteral("Installed voice files verified") : error;
            notify();
        });'''),
    ('        watcher.waitForFinished();', '        watcher.waitForFinished();\n        verificationWatcher.waitForFinished();'),
    ('        return reply!=nullptr || extracting;', '        return reply!=nullptr || extracting || verificationActive;'),
    ('    bool installing() const {', '    bool verifying() const { return verificationActive; }\n\n    bool installing() const {'),
    ('    Q_INVOKABLE void select(const QString &id) {', '''    Q_INVOKABLE QVariantMap voiceInformation(const QString &id) const {
        QVariantMap result;
        if(info(id).isEmpty()) return result;
        const auto m=VoiceAttribution::identity(id);
        const bool present=installed(id);
        result=m.toVariantMap();
        result["installed"]=present;
        result["canVerify"]=present && !m.isEmpty();
        const auto record=present ? VoiceAttribution::readRecord(path(id),m) : QJsonObject();
        result["verification"]=record.value("verification").toString();
        result["verified_at"]=record.value("verified_at").toString();
        return result;
    }

    Q_INVOKABLE void verifyVoice(const QString &id) {
        if(busy() || playbackBusy || !installed(id)) return;
        const auto m=VoiceAttribution::identity(id);
        if(m.isEmpty()) { message="No trusted voice identity available"; notify(); return; }
        const QString directory=path(id);
        verificationActive=true;
        message="Verifying installed voice files...";
        emit changed();
        verificationWatcher.setFuture(QtConcurrent::run([directory,m](){
            return VoiceAttribution::verify(directory,m);
        }));
    }

    Q_INVOKABLE void select(const QString &id) {'''),
    ('''        if(QDir(path(id)).removeRecursively())
            message="Voice removed";
        else''', '''        if(!VoiceAttribution::invalidate(path(id))) {
            message="Cannot remove previous voice attribution";
            notify();
            return;
        }
        if(QDir(path(id)).removeRecursively())
            message="Voice removed";
        else'''),
    ('        current=id;\n        cancelled.store(false);', '''        if(!VoiceAttribution::invalidate(path(id))) {
            fail("Cannot invalidate previous voice attribution");
            return;
        }
        current=id;
        cancelled.store(false);'''),
    ('    QFutureWatcher<QString> watcher;', '    QFutureWatcher<QString> watcher;\n    QFutureWatcher<QString> verificationWatcher;\n    bool verificationActive=false;')
])
page = edit("qml/pages/VoiceLicencePage.qml", [
    ('    property var voice: ({})', '''    property var voice: ({})
    property var information: {
        var revision = voiceModels.revision
        return voiceModels.voiceInformation(voice.id || "")
    }'''),
    ('value: page.voice.license ||', 'value: page.information.license || page.voice.license ||'),
    ('visible: !page.voice.license', 'visible: !page.information.license && !page.voice.license'),
    ('            SectionHeader {\n                text: qsTr("Attribution")', '''            DetailItem {
                label: qsTr("Creator")
                visible: !!page.information.creator
                value: page.information.creator || ""
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                visible: !!page.information.qualification
                text: page.information.qualification || ""
            }
            DetailItem {
                label: qsTr("Public distribution")
                value: page.information.public_distribution_approved === true
                       ? qsTr("Approved identity") : qsTr("Not approved")
            }
            SectionHeader {
                text: qsTr("Installed file verification")
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                text: !page.information.installed ? qsTr("Not installed")
                      : page.information.verification === "recovered"
                        ? (page.information.public_distribution_approved === true
                           ? qsTr("Verified installed files") : qsTr("Verified private candidate files"))
                        : qsTr("Installed files not verified")
            }
            DetailItem {
                label: qsTr("Last verified")
                visible: !!page.information.verified_at
                value: page.information.verified_at || ""
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Verify installed voice")
                visible: page.information.canVerify === true
                enabled: !voiceModels.busy && !tts.busy
                onClicked: voiceModels.verifyVoice(page.voice.id)
            }
            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                running: voiceModels.verifying
                visible: running
                size: BusyIndicatorSize.Medium
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                text: voiceModels.status
            }
            SectionHeader {
                text: qsTr("Attribution")'''),
    ('''text: page.voice.attribution &&
                      page.voice.attribution.length > 0
                      ? page.voice.attribution.join("\\n\\n")''', '''text: page.information.attribution && page.information.attribution.length > 0
                      ? page.information.attribution.join("\\n\\n")
                      : page.voice.attribution && page.voice.attribution.length > 0
                        ? page.voice.attribution.join("\\n\\n")'''),
    ('visible: !!page.voice.source_revision\n                text: page.voice.source_revision || ""', 'visible: !!(page.information.source_revision || page.voice.source_revision)\n                text: page.information.source_revision || page.voice.source_revision || ""'),
    ('text: qsTr("Piper neural voice, distributed through the Sherpa-ONNX model repository.")', 'text: page.information.engine === "piper-vits" ? qsTr("Native Piper voice. Provenance describes the known identity, not unverified installed files.") : qsTr("Legacy neural voice; source identity may be unverified.")'),
    ('"https://github.com/k2-fsa/sherpa-onnx"','page.voice.id === "piper-sv_SE-nst-medium" ? "https://huggingface.co/KBLab/piper-tts-nst-swedish" : "https://github.com/k2-fsa/sherpa-onnx"')
])
listing = edit("qml/pages/VoiceModelsPage.qml", [
    ('visible: voiceModels.busy\n        spacing:', 'visible: voiceModels.busy && !voiceModels.verifying\n        spacing:')
])
for p,s in (manager,page,listing):
    p.write_text(s)
    print("PASS: Integrated",p.relative_to(ROOT))
