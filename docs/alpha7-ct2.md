# Alpha7a: isolated CTranslate2 ARM64 experiment

Fetch on the Debian host, then compile inside the existing Sailfish SDK:
    
    bash scripts/fetch-ct2.sh
    sfdk build-shell bash scripts/build-ct2-probe.sh

Initial versions are CTranslate2 v4.6.0 and SentencePiece v0.2.0. CPU-only
Ruy, INT8 inference, no Python on device. Build parallelism is limited to 2.
No OpenMP for the first isolation test. The application stays at Alpha6e.
The experimental library exposes only a narrow C ABI and is loaded by a
separate command-line probe, not the GUI.

Copy both binaries to the Jolla and run from their directory:

    chmod +x lingua-ct2-probe
    ./lingua-ct2-probe ./liblingua-ct2.so

Then, after preparing an official M2M-100 model using the matching CT2
conversion version, run:

    ./lingua-ct2-probe ./liblingua-ct2.so /path/to/model de fr "Der Zug fährt morgen um acht Uhr ab."

The probe reports load/inference time and peak RSS. Model tokenization,
target prefix, decoding and ABI need device validation. The prototype is
only for trusted reviewed model directories and short text; language-code
validation against the pack manifest and UI integration belong to Alpha8.
No public download or packaging change has been made.
