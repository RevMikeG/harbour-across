// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "engine.h"
#include <QLibrary>
#include <QDebug>
#include <memory>
#include <stdexcept>
namespace {
using Translate = int (*)(const char *, const char *, const char **, const char **);
using Reset = void (*)();
std::unique_ptr<QLibrary> library;
Translate translateFn = nullptr;
Reset resetFn = nullptr;
void load() {
    if (translateFn) return;
    auto candidate = std::unique_ptr<QLibrary>(new QLibrary("/usr/share/harbour-across/lib/libacross-engine.so"));
    if (!candidate->load()) throw std::runtime_error(candidate->errorString().toStdString());
    auto translate = reinterpret_cast<Translate>(candidate->resolve("lingua_engine_translate"));
    auto reset = reinterpret_cast<Reset>(candidate->resolve("lingua_engine_reset"));
    if (!translate || !reset) throw std::runtime_error("Offline engine API missing");
    candidate->setLoadHints(QLibrary::PreventUnloadHint);
    library = std::move(candidate);
    translateFn = translate;
    resetFn = reset;
    qInfo("Across: private engine loaded");
}
}
std::string linguaTranslate(const std::string &config, const std::string &text) {
    load();
    const char *result = nullptr, *error = nullptr;
    if (translateFn(config.c_str(), text.c_str(), &result, &error))
        throw std::runtime_error(error ? error : "Translation failed");
    return result ? result : "";
}
void linguaResetEngine() { if (resetFn) resetFn(); }

namespace {
using CtTranslate=int(*)(const char*,const char*,const char*,const char*,const char**,const char**);
std::unique_ptr<QLibrary> ctLibrary;
CtTranslate ctTranslate=nullptr;
Reset ctReset=nullptr;
}
std::string linguaCt2Translate(const std::string &path,const std::string &from,const std::string &to,const std::string &text){
    if(!ctTranslate){
        auto lib=std::unique_ptr<QLibrary>(new QLibrary("/usr/share/harbour-across/lib/libacross-ct2.so"));
        lib->setLoadHints(QLibrary::PreventUnloadHint);
        if(!lib->load())throw std::runtime_error(lib->errorString().toStdString());
        auto translate=reinterpret_cast<CtTranslate>(lib->resolve("lingua_ct2_translate"));
        auto reset=reinterpret_cast<Reset>(lib->resolve("lingua_ct2_reset"));
        if(!translate||!reset)throw std::runtime_error("Universal engine ABI missing");
        ctLibrary=std::move(lib);ctTranslate=translate;ctReset=reset;
    }
    const char *out=nullptr,*err=nullptr;
    if(ctTranslate(path.c_str(),from.c_str(),to.c_str(),text.c_str(),&out,&err))throw std::runtime_error(err?err:"Universal translation failed");
    return out?out:"";
}
void linguaCt2Reset(){if(ctReset)ctReset();}
