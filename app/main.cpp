// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <sailfishapp.h>
#include <QGuiApplication>
#include <QQuickView>
#include <QQmlContext>
#include <memory>
#include "translator.h"
#include "catalogue.h"
#include "history.h"
#include "ocr.h"
#include "speechmodels.h"
#include "speech.h"
#include "tts.h"
#include "voicemodels.h"
int main(int argc, char **argv) {
    std::unique_ptr<QGuiApplication> app(SailfishApp::application(argc, argv));
    TranslationHistory history;
    Translator translator;
    QObject::connect(&translator,&Translator::translated,&history,&TranslationHistory::record);
    Catalogue catalogue;
    Ocr ocr;
    SpeechModels speechModels;
    Speech speech(&speechModels);
    VoiceModels voiceModels;
    Tts tts(&voiceModels);
    QObject::connect(&tts, &Tts::changed, &voiceModels, [&]() {
        voiceModels.setPlaybackBusy(tts.busy());
    });
    std::unique_ptr<QQuickView> view(SailfishApp::createView());
    view->rootContext()->setContextProperty("translator", &translator);
    view->rootContext()->setContextProperty("catalogue", &catalogue);
    view->rootContext()->setContextProperty("historyStore", &history);
    view->rootContext()->setContextProperty("ocr", &ocr);
    view->rootContext()->setContextProperty("speech", &speech);
    view->rootContext()->setContextProperty("speechModels", &speechModels);
    view->rootContext()->setContextProperty("tts", &tts);
    view->rootContext()->setContextProperty("voiceModels", &voiceModels);
    view->setSource(SailfishApp::pathTo("qml/harbour-across.qml"));
    view->show();
    return app->exec();
}
