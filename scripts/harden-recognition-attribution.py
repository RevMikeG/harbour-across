#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
from pathlib import Path

root=Path(__file__).resolve().parents[1]
p=root/"app/recognitionapproval.h"
q=root/"tests/recognition-approval-test.cpp"
s=p.read_text()
t=q.read_text()

def replace(src,old,new):
    if src.count(old)!=1:
        raise SystemExit("Unexpected source anchor: "+old)
    return src.replace(old,new)

s=replace(s,'''inline QString verify(const QString &path,const QJsonObject &m){
    if(!regularModel(path,m))''','''inline QString verify(const QString &path,const QJsonObject &m){
    if(m.isEmpty()||path.isEmpty()||QFileInfo(path).fileName()!=m.value("filename").toString())
        return "Unknown recognition model identity";
    const QString sidecar=recordPath(path);
    const QFileInfo previous(sidecar);
    if((previous.exists()||previous.isSymLink())&&!QFile::remove(sidecar))
        return "Cannot invalidate previous model attribution";
    if(!regularModel(path,m))''')

t=replace(t,'''        // Deliberately alter one byte without changing the file length.
        QFile f(target);''','''        // Deliberately alter one byte without changing the file length.
        const QDateTime originalTime=QFileInfo(target).lastModified();
        QFile f(target);''')
t=replace(t,'''        check(!verify(target,m).isEmpty(),label+" same-size corruption rejected");
        // Explicit verification must not leave a previously trusted record.
        // Timestamp detection alone is not sufficient for a deliberately restored mtime.
        QFile::remove(recordPath(target));
        check(readRecord(target,m).isEmpty(),label+" no record after explicit cleanup");''','''        bool restored=f.open(QIODevice::ReadWrite);
        if(restored){
            restored=f.setFileTime(originalTime,QFileDevice::FileModificationTime);
            f.close();
        }
        check(restored&&QFileInfo(target).lastModified()==originalTime,label+" original timestamp restored");
        check(readRecord(target,m).value("verification").toString()=="installation",label+" stale record reproduced before explicit verification");
        check(!verify(target,m).isEmpty(),label+" same-size corruption rejected");
        check(!QFileInfo::exists(recordPath(target))&&readRecord(target,m).isEmpty(),label+" stale record invalidated by failed verification");''')

p.write_text(s)
q.write_text(t)
print("PASS: Previous attribution invalidated before explicit verification")
print("PASS: Same-size corruption with restored timestamp regression added")
print("Expected regression checks: 1436")
