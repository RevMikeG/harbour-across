// SPDX-License-Identifier: MPL-2.0
#include <QCoreApplication>
#include <QTextStream>
#include <QStringList>
#include "voiceapproval.h"
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);
    int passed=0, failed=0;
    auto check=[&](bool ok, const QString &name) {
        out << (ok ? "PASS: " : "FAIL: ") << name << "\n";
        if(ok) ++passed; else ++failed;
    };
    const QJsonObject entry{
        {"id","piper-sv_SE-test-medium"}, {"engine","piper-vits"},
        {"sha256",QString(64,'a')}, {"size",59859856},
        {"url","https://example.invalid/piper-sv_SE-test-medium.tar.bz2"},
        {"license","CC0-1.0"}, {"creator","Synthetic fixture"},
        {"attribution",QJsonArray{"Synthetic fixture"}},
        {"source_revision","test-revision"},
        {"model_sha256",QString(64,'b')}, {"config_sha256",QString(64,'c')}
    };
    const QJsonArray fixture{entry};
    const QVariantMap v=entry.toVariantMap();
    check(VoiceApproval::matches(v,fixture),"Exact synthetic identity accepted");
    check(!VoiceApproval::matches(v,QJsonArray()),"Empty allowlist denies");
    for(const auto &key : entry.keys()) {
        auto changed=v;
        changed.remove(key);
        check(!VoiceApproval::matches(changed,fixture),"Missing "+key+" rejected");
        changed=v;
        changed[key]="different";
        check(!VoiceApproval::matches(changed,fixture),"Changed "+key+" rejected");
    }
    auto changed=v;
    changed["url"]="http://example.invalid/test";
    check(!VoiceApproval::validDownload(changed),"HTTP rejected");
    changed=v; changed["id"]="../unsafe";
    check(!VoiceApproval::validDownload(changed),"Unsafe ID rejected");
    changed=v; changed["size"]=0;
    check(!VoiceApproval::validDownload(changed),"Zero size rejected");
    changed=v; changed["size"]=536870913;
    check(!VoiceApproval::validDownload(changed),"Oversized archive rejected");
    changed=v; changed["sha256"]=QString(64,'z');
    check(!VoiceApproval::validDownload(changed),"Nonhex checksum rejected");
#ifdef ACROSS_INTERNAL_DEVELOPMENT
    check(VoiceApproval::permitted(v),"Development accepts valid test identity");
#else
    check(!VoiceApproval::permitted(v),"Production rejects unknown test identity");
#endif
    check(!VoiceApproval::permitted(changed),"Invalid identity rejected in either mode");
    out << "TOTAL PASSED: " << passed << "\nTOTAL FAILED: " << failed << "\n";
    return failed?1:0;
}
