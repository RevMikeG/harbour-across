<p align="center">
  <img src="icons/harbour-across.svg" width="112" alt="Across application icon">
</p>

<h1 align="center">Across</h1>

<p align="center"><strong>Native, private, offline translation for Sailfish OS.</strong></p>

<p align="center">
  <a href="https://github.com/RevMikeG/harbour-across/releases">Releases</a> ·
  <a href="#getting-started">Getting started</a> ·
  <a href="#privacy">Privacy</a> ·
  <a href="#roadmap">Roadmap</a> ·
  <a href="https://github.com/RevMikeG/harbour-across/issues">Feedback</a>
</p>

Across is a native Sailfish OS translation app that runs neural translation and image text recognition directly on your phone. Download the languages you need, then translate without an internet connection — at home, while travelling, or wherever connectivity is limited.

No translation account, API key, subscription, Android compatibility layer or cloud inference is required.

> **0.2.0 Beta (published as Lingua):** The first public beta is [available on GitHub Releases](https://github.com/RevMikeG/harbour-across/releases/tag/v0.2.0-beta) for AArch64 Sailfish OS devices. Release 2 passed the Sailfish SDK Harbour validator; core functionality has been tested on a Jolla. Jolla Store approval is separate. Feedback and compatibility reports are welcome.

> **Across 0.3.0:** Native offline speech recognition, multilingual speech synthesis, reviewed neural voice downloads and redesigned Sailfish launcher artwork. The full AArch64 release is being prepared; binary publication remains pending final source and licence review. See [0.3.0 release notes](docs/releases/0.3.0.md).

The 0.3.0 development version is renamed Across. It uses a distinct package and Sailjail identity. Existing Lingua users must migrate their own data before first launch; see [migration instructions](docs/rename-across.md).


<!-- across-beta1-screenshots -->
## Screenshots

Screenshots below show the earlier Beta 1 interface.

<p align="center">
  <img src="docs/screenshots/beta1/text-translation.webp" width="220" alt="English-to-German offline text translation with playback and favourites" />
  <img src="docs/screenshots/beta1/image-translation.webp" width="220" alt="Image translation screen with camera and French text recognition options" />
  <img src="docs/screenshots/beta1/voice-recording.webp" width="220" alt="Offline speech recording in the translation interface" />
</p>

<p align="center">
  <img src="docs/screenshots/beta1/speech-models.webp" width="220" alt="Whisper Tiny and Base offline speech recognition model management" />
  <img src="docs/screenshots/beta1/language-management.webp" width="220" alt="Language management with direct translation packs and the optional 100-language model" />
</p>
<!-- /across-beta1-screenshots -->
## Features

### Translate text offline

- Native Sailfish interface with familiar gestures, clipboard integration and language swapping.
- Download individual language packs for the languages you actually use.
- Optional universal model supporting 100 languages and up to 9,900 direct translation directions.
- Direct neural translation without deliberately routing through an intermediate language.
- Responsive background processing, with support for longer passages and cancellation of displayed results.
- Searchable local translation history and favourites.

### Translate text from photographs and screenshots

- Take a photograph using the phone's camera or choose an existing image from Pictures.
- Download individual offline text recognition (OCR) language packs.
- Review and edit recognised text before passing it to the translation screen.
- Rotate images, select a region of text by dragging over the preview, and optionally enhance contrast.
- Image recognition takes place locally; your photographs are not uploaded.

### Offline speech (0.3.0 development)

- Record speech using downloadable Whisper Tiny or Base models.
- Edit recognised text before translating.
- Listen to original and translated text using built-in basic offline speech or separately downloaded neural voices.
- Select voices independently for each language and adjust speaking speed in Settings.
- Speech inference runs locally; microphone recordings and generated speech are not uploaded.

### Manage your own language packs

- Choose compact dedicated translation models or the broader universal model.
- Download both available translation directions together, skipping models already installed.
- Review installed translation packs and their storage usage, and remove ones you no longer need.
- Manage recognition languages independently of translation models.

## Installation

Across currently targets 64-bit ARM (AArch64) Sailfish OS devices. Development uses the SailfishOS-5.1.0.11-aarch64 SDK target.

For the earlier Lingua beta, download the AArch64 RPM from the [0.2.0 Beta release](https://github.com/RevMikeG/harbour-across/releases/tag/v0.2.0-beta). The release also includes the corresponding source archive and SHA-256 checksums.

Transfer the RPM to your phone and install it using Sailfish OS's local package installation facilities, or use `pkcon install-local` from the terminal with appropriate privileges. Launch Across normally from the application grid.

Allow the relevant Sailjail permissions when requested. Models are downloaded separately, so you do not need to install every supported language.

## Getting started

### Text translation

1. Open the pull-down menu and choose **Manage languages → Download language packs**.
2. Refresh the catalogue if necessary.
3. Choose two languages and download the available translation directions.
4. Return to the main screen and select your source and target languages.
5. Type or paste text, then tap **Translate**.

You can copy the result, swap languages or save it as a favourite.

### Universal language pack

If you regularly use several languages, open **Manage languages → Universal language pack** and download the optional M2M-100 model.

The quantised model supports 100 languages in up to 9,900 direct directions. The download is approximately 440 MiB; allow around 1.2 GiB of free space during installation. The pack is distributed through the [Lingua Models repository](https://github.com/RevMikeG/lingua-models/releases/tag/m2m100-418m-int8-v2).

Across prefers dedicated translation models by default where available. Enable **Prefer universal model** in Settings to change that behaviour. Quality and performance vary by language and device.

### Image translation

1. Choose **Translate from image** from the pull-down menu.
2. Take a photograph or select an existing image.
3. Select a recognition language. If it is not installed, Across offers to download it.
4. Rotate the image or drag across the preview to select a smaller text region. Contrast enhancement is optional.
5. Tap **Recognise text**.
6. Correct the recognised text if needed, then tap **Use text for translation**.
7. Select your target language and translate.

Recognition packs are separate from translation packs. Downloading one does not automatically install the other. Recognition works offline once the relevant pack is installed.

For best results, use sharp images with clearly printed text and good lighting. Recognition accuracy varies with the image and language.

### History and favourites

Automatic translation history is **off by default**. Enable it in Settings or History and favourites if desired. Across retains the latest 200 ordinary history entries and protects favourites from automatic pruning.

You can save a favourite even with history disabled, search saved text, restore earlier translations and clear ordinary history without losing favourites. Turning history off does not delete existing records; deletion controls are available separately.

## Privacy

Across is designed around local processing.

- Translation, text recognition and speech inference run on your device in the development version.
- Your text, speech recordings and photographs are not sent to a translation or recognition service.
- Internet access is needed for downloading catalogues and language models, not for inference after installation.
- No Across account or personal server is required.
- Saved translations and favourites are stored locally in application storage, not separately encrypted.
- Camera captures use temporary application cache storage. Temporary images are cleaned up when leaving image translation or starting the application.

Sailjail permissions are used for Internet access, Pictures access and Camera capture. Internet access lets Across contact model repositories; those services may receive ordinary download request metadata. Camera and Pictures permissions enable the corresponding image features.

## Languages and technology

Across brings together established neural translation and OCR projects rather than relying on a proprietary online translation API.

| Engine or model | Purpose |
| --- | --- |
| Bergamot / Marian | Compact dedicated neural translation models |
| CTranslate2 / M2M-100 | Optional multilingual offline translation |
| Tesseract / Leptonica | Offline image text recognition |

Dedicated translation packs are discovered from [TranslateLocally](https://translatelocally.com/), [OPUS-MT](https://github.com/Helsinki-NLP/OPUS-MT-app), [HPLT](https://github.com/hplt-project/bitextor-mt-models) and [Mozilla Firefox Translations](https://github.com/mozilla/firefox-translations-models). The universal pack uses [Meta M2M-100](https://huggingface.co/facebook/m2m100_418M). Recognition packs use [tessdata_fast 4.1.0](https://github.com/tesseract-ocr/tessdata_fast/tree/4.1.0).

Not every dedicated language pair is available in both directions. Model availability depends on the upstream catalogues. The universal pack provides wider coverage, but translation quality varies and important translations should be checked by a fluent speaker.

Translation model downloads use integrity checks appropriate to their source. Across uses SHA-256 checks for newly downloaded OCR models against a manifest bundled into the RPM. Previously installed OCR models remain usable without retrospective verification.

## Roadmap

| Feature | Status |
| --- | --- |
| Native offline text translation and language management | Tested |
| Universal 100-language translation pack | Tested |
| Local history and favourites | Tested |
| Camera, image import and offline OCR | Tested in Alpha11e1 |
| Rotation, cropping, contrast enhancement and OCR checksum verification | Tested in Alpha11e1 |
| Wider device testing and bug fixes | 0.2.0 public beta |
| Sailfish SDK Harbour validation | Passed for 0.2.0-1 |
| Jolla Store submission | Pending |
| Stable release | Following beta feedback and testing |

The roadmap describes planned development, not guaranteed release dates.

## Feedback and contributions

Across is developed by Mike Green. Feedback from the Sailfish community is especially welcome, including language model availability, translation quality, OCR accuracy, device compatibility and usability.

Please use [GitHub Issues](https://github.com/RevMikeG/harbour-across/issues) to report problems or suggest improvements. Include your Across version, Sailfish OS version, device model and steps to reproduce the problem. Avoid sharing private translation text or photographs in public reports.

## Building from source

The current package is **harbour-across 0.3.0, RPM release 22 (Beta 2)**, for AArch64. The tested development target is `SailfishOS-5.1.0.11-aarch64`. Run host commands on Linux (the maintainer uses Debian); run cross-compilation through the Sailfish SDK, not the host compiler.

### Build an RPM in the prepared development workspace

This is the maintained incremental build procedure. It assumes the pinned native dependencies described below have already been prepared. Do not delete the ignored `.build` directories: they contain native build inputs that are not supplied by a plain Git checkout.

The workspace layout is:

```text
sailfish-dev/
  harbour-across/
  harbour-lingua-repro/   # external Sherpa build/adapter checkout
  across-upstream-audit/ # needed for corresponding-source packaging
```

Install the Sailfish SDK and its AArch64 target, ensure `sfdk` is on PATH, and install host Python/CairoSVG (Debian: `sudo apt install python3-cairosvg`). The SDK build environment needs Python 3, Bash, GCC/G++, Qt/qmake, CMake, Ninja, make, binutils and RPM build tools.

From the existing Across checkout:

```bash
cd ~/sailfish-dev/harbour-across
git fetch origin
git switch feature/beta2-ui
git pull --ff-only origin feature/beta2-ui

(
set -euo pipefail
python3 scripts/render-icons.py
python3 scripts/check-pulley-menus.py
python3 scripts/validate-release-catalogue.py
python3 scripts/generate-voice-identities.py --check
sfdk config target=SailfishOS-5.1.0.11-aarch64

sfdk build-shell bash -c '
unset ACROSS_DEVELOPMENT_BUILD
export ACROSS_INTERNAL_PRODUCTION_TEST=1
export ACROSS_SHERPA_ROOT="$(realpath ../harbour-lingua-repro)"
bash scripts/package-ui.sh
' 2>&1 | tee /tmp/across-beta2-build.log

RPM=".build/rpmbuild-ui/RPMS/aarch64/harbour-across-0.3.0-22.aarch64.rpm"
test -s "$RPM"
sfdk check -s harbour "$RPM"
sfdk check -s rpmlint "$RPM"
sha256sum "$RPM"
)
```

The RPM is written to:

```text
.build/rpmbuild-ui/RPMS/aarch64/harbour-across-0.3.0-22.aarch64.rpm
```

This command uses the production catalogue and native release-style packaging, but the current packaging script explicitly permits it only as an **internal production-mode test**. It does not grant permission to redistribute the binary. Do not use `ACROSS_DEVELOPMENT_BUILD=1` for a release candidate, disable the distribution gate, or regenerate evidence checksums merely to bypass integrity failures.

### Fresh checkout and native prerequisites

A fresh checkout alone is not sufficient to build the current RPM. The following steps prepare the translation and OCR source trees; speech prerequisites must also be prepared before invoking the packaging script.

```bash
git clone --branch feature/beta2-ui https://github.com/RevMikeG/harbour-across.git
cd harbour-across
sudo apt install python3-cairosvg
python3 scripts/render-icons.py

mkdir -p .build
git clone https://github.com/browsermt/bergamot-translator.git .build/bergamot
git -C .build/bergamot checkout --detach 9271618
git -C .build/bergamot submodule update --init --recursive

bash scripts/fetch-ct2.sh
bash scripts/fetch-ocr.sh
bash scripts/fetch-harbour-deps.sh
bash scripts/prepare-ocr-checksums.sh

sfdk config target=SailfishOS-5.1.0.11-aarch64
sfdk build-init
sfdk build-shell --maintain zypper install -y libarchive-devel
sfdk build-shell bash scripts/build-sailfish.sh -DCMAKE_POSITION_INDEPENDENT_CODE=ON
```

Before packaging, confirm these additional inputs exist and match the recorded source revisions and integrity manifests:

| Input | Required location |
| --- | --- |
| Private static dependency sources (including Bzip2, which the current fetch-harbour-deps script does not fetch) | `.build/harbour-src/{libarchive,zstd,zlib,pcre2,bzip2}` |
| Whisper source (pinned revision `4979e04f5dcaccb36057e059bbaed8a2f5288315`) | `.build/whisper.cpp` |
| Whisper private adapter | `.build/whisper-private/liblingua-whisper.so` |
| Sherpa source and licence | `$ACROSS_SHERPA_ROOT/.build/sherpa-onnx/` |
| Sherpa private adapter and its dependency trees | `$ACROSS_SHERPA_ROOT/.build/sherpa-aarch64/liblingua-tts.so`, `_deps/*-src` in the same build directory |
| Independently generated eSpeak data | `.build/espeak-data-audit/build-native/espeak-ng-data/` |
| Native Piper libraries and pinned PIC eSpeak installation (headers, static libraries and data) | `.build/piper-aarch64-local/` |
| Reviewed model and native-library notices and checksums | `licensing/evidence/`, `licenses/` |

Once the pinned Whisper source is prepared, build its adapter with:

```bash
sfdk build-shell bash scripts/build-whisper-private.sh
```

The packaging script builds the private Harbour dependencies, CTranslate2 adapter and eSpeak fallback, and builds/reuses the Bergamot and OCR adapters as required. It verifies Piper and eSpeak data against the checked-in evidence before packaging. To force the private Bergamot rebuild, set `LINGUA_REBUILD_ENGINE=1` inside the same SDK build-shell command.

See [ONNX Runtime provenance](docs/provenance/onnxruntime-1.28.2.md) for the exact upstream revision, distributor recipe and dependency checksums. The full clean-room preparation procedure for the external Sherpa, Piper and eSpeak build trees is not yet verified end to end in this README; use the matching native source/build evidence rather than substituting arbitrary upstream versions. The incremental procedure above is the route used for release 22.

### Install on a Sailfish device

Transfer the RPM to the device. With developer mode enabled, for example:

```bash
devel-su pkcon install-local harbour-across-0.3.0-22.aarch64.rpm
```

For testing over a trusted local network, serve the RPM directory from the development host:

```bash
cd .build/rpmbuild-ui/RPMS/aarch64
python3 -m http.server 8000 --bind 0.0.0.0
```

Open the host's LAN address on port 8000 on the phone. Stop the server after downloading.

### Prepare the corresponding-source archive

After the RPM build and validation, from the repository root in the prepared workspace:

```bash
ACROSS_SHERPA_ROOT="$(realpath ../harbour-lingua-repro)" \
    bash scripts/prepare-release-source.sh
sha256sum -c .build/release/harbour-across-0.3.0-22-source.tar.gz.sha256
```

The source packaging script also requires the pinned Piper source/dependency trees and the external ONNX Runtime audit workspace (`../across-upstream-audit` by default; override with `ACROSS_ORT_AUDIT_ROOT`). See [distribution licensing](docs/distribution-licensing.md). Archive integrity and Harbour validation are separate from verification of corresponding-source completeness and licence obligations.

## Developer documentation

Across uses a native Qt Quick / Silica interface and background processing. The translation and recognition engines are isolated in private shared libraries with narrow C interfaces. Model files are installed separately from the application.

The native builds use Bergamot/Marian, CTranslate2 4.6.0 with SentencePiece 0.2.0, Tesseract 5.5.0 and Leptonica 1.85.0. The OCR checksum preparation script generates a manifest from the upstream recognition model tag on the build host.

- [Model repository audit](docs/model-sources.md)
- [Tatoeba / Marian and M2M-100 preparation](docs/alpha6d-experiments.md)
- [Mozilla model preparation](docs/alpha6e-mozilla.md)
- [CTranslate2 ARM64 experiment and benchmarking](docs/alpha7-ct2.md)

The standalone OCR probe can be built with `sfdk build-shell bash scripts/build-ocr-probe.sh`; use `bash scripts/prepare-ocr-test.sh` to prepare a sample recognition fixture on the host.

## Licence and acknowledgements

Across builds upon the work of the Sailfish OS community and the developers and contributors behind Bergamot, Marian, CTranslate2, SentencePiece, M2M-100, Tesseract, Leptonica, TranslateLocally, OPUS-MT, HPLT and Mozilla Firefox Translations.

Across's original source code is licensed under the [Mozilla Public License 2.0](LICENSE). See [COPYRIGHT](COPYRIGHT) for attribution. Bundled third-party components and separately downloaded models retain their own licences. The RPM includes upstream notices; corresponding source for the release accompanies the binary on GitHub Releases. See the [licensing review](docs/licensing-review.md) for remaining distribution checks.

---

<p align="center"><strong>Across languages. Across borders. Always private.</strong></p>
