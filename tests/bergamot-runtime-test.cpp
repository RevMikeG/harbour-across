// SPDX-License-Identifier: MPL-2.0

#include <dlfcn.h>
#include <cstdio>
#include <cstring>

using Translate = int (*)(
    const char *,
    const char *,
    const char **,
    const char **
);

using Reset = void (*)();

int main(int argc, char **argv)
{
    if (argc != 4) {
        std::fprintf(
            stderr,
            "Usage: %s ENGINE CONFIG TEXT\n",
            argv[0]
        );
        return 2;
    }

    void *library = dlopen(
        argv[1], RTLD_NOW | RTLD_LOCAL
    );

    if (!library) {
        std::fprintf(
            stderr,
            "Engine load failed: %s\n",
            dlerror()
        );
        return 3;
    }

    auto translate = reinterpret_cast<Translate>(
        dlsym(library, "lingua_engine_translate")
    );

    auto reset = reinterpret_cast<Reset>(
        dlsym(library, "lingua_engine_reset")
    );

    if (!translate || !reset) {
        std::fprintf(
            stderr,
            "Missing engine exports\n"
        );
        dlclose(library);
        return 4;
    }

    const char *result = nullptr;
    const char *error = nullptr;

    int status = translate(
        argv[2],
        argv[3],
        &result,
        &error
    );

    if (status != 0 || !result || !*result) {

        std::fprintf(
            stderr,
            "Translation failed: %s\n",
            error ? error : "Empty result"
        );

        reset();
        dlclose(library);
        return 5;
    }

    std::printf("%s\n", result);
    std::fflush(stdout);

    reset();
    dlclose(library);

    return 0;
}
