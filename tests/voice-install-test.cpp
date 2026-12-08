// SPDX-License-Identifier: MPL-2.0

#include <QCoreApplication>
#include <QTextStream>
#include <QString>
#include <atomic>

#include "voiceinstall.h"

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    QTextStream out(stdout);
    QTextStream err(stderr);

    const QStringList args=app.arguments();

    if(args.size()!=5 && args.size()!=6) {
        err << "Usage: voice-install-test "
            << "ARCHIVE DESTINATION ID EXPECTATION "
            << "[cancel]\n";
        return 2;
    }

    const QString archive=args.at(1);
    const QString destination=args.at(2);
    const QString id=args.at(3);
    const QString expectation=args.at(4);

    if(expectation!="accept" &&
       expectation!="reject") {
        err << "Invalid expectation\n";
        return 2;
    }

    std::atomic<bool> cancelled(
        args.size()==6 && args.at(5)=="cancel"
    );

    const QString result=VoiceInstall::extract(
        archive,
        destination,
        id,
        &cancelled
    );

    const bool accepted=result.isEmpty();
    const bool expected=expectation=="accept";

    out << "Result: "
        << (accepted ? "ACCEPTED" : "REJECTED")
        << "\n";

    if(!result.isEmpty())
        out << "Reason: " << result << "\n";

    if(accepted!=expected) {
        out << "FAIL: Unexpected installer result\n";
        return 1;
    }

    if(accepted) {
        const QString installed=
            destination+"/"+id;

        if(!VoiceInstall::valid(installed)) {
            out << "FAIL: Installed voice invalid\n";
            return 1;
        }

        out << "Data directory: "
            << VoiceInstall::dataPath(installed)
            << "\n";
    }

    out << "PASS\n";
    return 0;
}
