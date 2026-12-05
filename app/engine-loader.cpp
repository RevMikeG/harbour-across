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
    auto candidate = std::unique_ptr<QLibrary>(new QLibrary("/usr/share/harbour-lingua/lib/liblingua-engine.so"));
    if (!candidate->load()) throw std::runtime_error(candidate->errorString().toStdString());
    auto translate = reinterpret_cast<Translate>(candidate->resolve("lingua_engine_translate"));
    auto reset = reinterpret_cast<Reset>(candidate->resolve("lingua_engine_reset"));
    if (!translate || !reset) throw std::runtime_error("Offline engine API missing");
    candidate->setLoadHints(QLibrary::PreventUnloadHint);
    library = std::move(candidate);
    translateFn = translate;
    resetFn = reset;
    qInfo("Lingua: private engine loaded");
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
