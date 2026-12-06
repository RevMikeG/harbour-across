#pragma once

struct SpeechModelInfo {
    const char *id;
    const char *filename;
    const char *sha256;
    long long size;
};

static const SpeechModelInfo speechModelInfo[] = {
    {"tiny", "ggml-tiny-q5_1.bin", "818710568da3ca15689e31a743197b520007872ff9576237bda97bd1b469c3d7", 32152673LL},
    {"base", "ggml-base-q5_1.bin", "422f1ae452ade6f30a004d7e5c6a43195e4433bc370bf23fac9cc591f01a8898", 59707625LL},
};
