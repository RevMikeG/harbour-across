// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "engine.h"
#include "translator/service.h"
#include "translator/parser.h"
#include <memory>
#include <stdexcept>
using namespace marian::bergamot;
namespace {
std::unique_ptr<BlockingService> service;
std::shared_ptr<TranslationModel> model;
std::string loaded;
}
void linguaResetEngine() {
    model.reset(); service.reset(); loaded.clear();
}
std::string linguaTranslate(const std::string &config, const std::string &text) {
    // Only the dedicated UI worker calls this API.
    marian::setThrowExceptionOnAbort(true);
    try {
        if (!service) {
            BlockingService::Config settings;
            settings.logger.level = "off";
            service.reset(new BlockingService(settings));
        }
        if (!model || loaded != config) {
            model.reset();
            loaded.clear();
            model = std::make_shared<TranslationModel>(parseOptionsFromFilePath(config), 1);
            loaded = config;
        }
        auto result = service->translateMultiple(model, {text}, {ResponseOptions()});
        if (result.empty()) throw std::runtime_error("No translation returned");
        return result.front().target.text;
    } catch (...) {
        linguaResetEngine();
        throw;
    }
}

namespace { std::string responseText, errorText; }
extern "C" __attribute__((visibility("default"))) int lingua_engine_translate(
    const char *config, const char *text, const char **result, const char **error) noexcept {
    *result = nullptr; *error = nullptr;
    try {
        responseText = linguaTranslate(config, text);
        *result = responseText.c_str();
        return 0;
    } catch (const std::exception &e) {
        errorText = e.what();
    } catch (...) {
        errorText = "Unknown translation error";
    }
    *error = errorText.c_str();
    return 1;
}
extern "C" __attribute__((visibility("default"))) void lingua_engine_reset() noexcept {
    try { linguaResetEngine(); } catch (...) {}
}
