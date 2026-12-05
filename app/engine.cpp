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
