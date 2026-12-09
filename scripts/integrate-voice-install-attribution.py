#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "app/voicemodels.h"
s = p.read_text()
old = '''        watcher.setFuture(QtConcurrent::run(
            [this,filename,destination,id]() {
                return VoiceInstall::extract(
                    filename,
                    destination,
                    id,
                    &cancelled
                );
            }
        ));'''
new = '''        // Capture the approval before starting the worker. Development
        // downloads without an exact public approval remain unverified.
        const auto approved=VoiceApproval::matches(voice,VoiceApproval::approvals())
            ? VoiceAttribution::identity(id) : QJsonObject();

        watcher.setFuture(QtConcurrent::run(
            [this,filename,destination,id,approved]() {
                const QString error=VoiceInstall::extract(
                    filename,
                    destination,
                    id,
                    &cancelled
                );
                if(!error.isEmpty() || approved.isEmpty())
                    return error;

                const QString directory=QDir(destination).absoluteFilePath(id);
                const QString verificationError=VoiceAttribution::verify(directory,approved);
                if(verificationError.isEmpty() && !cancelled.load())
                    return QString();

                // Never select a failed approved installation.
                const bool invalidated=VoiceAttribution::invalidate(directory);
                const bool removed=QDir(directory).removeRecursively();
                if(!invalidated || !removed)
                    return QStringLiteral("Voice verification failed; cleanup incomplete");
                return cancelled.load()
                    ? QStringLiteral("Installation cancelled")
                    : verificationError;
            }
        ));'''
assert s.count(old)==1, "Unexpected manager source; no changes written"
p.write_text(s.replace(old,new,1))
print("PASS: Automatic approved-download file verification integrated")
