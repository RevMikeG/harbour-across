<p align="center">
  <img src="icons/harbour-across.svg" width="112" alt="Across application icon">
</p>

<h1 align="center">Across</h1>

<p align="center"><strong>Native, offline-first translation for Sailfish OS.</strong></p>

<p align="center">
  <a href="https://github.com/RevMikeG/harbour-across/releases">Releases</a> ·
  <a href="#getting-started">Getting started</a> ·
  <a href="#privacy">Privacy</a> ·
  <a href="#roadmap">Roadmap</a> ·
  <a href="https://github.com/RevMikeG/harbour-across/issues">Feedback</a>
</p>

Across is a native Sailfish OS translation app that runs neural translation and image text recognition directly on your phone. Download the languages you need, then translate without an internet connection — at home, while travelling, or wherever connectivity is limited.

Offline translation requires no account, API key, subscription, Android compatibility layer or cloud inference. An optional online mode opens Proton Translate’s website.

> **0.2.0 Beta (published as Lingua):** The first public beta is [available on GitHub Releases](https://github.com/RevMikeG/harbour-across/releases/tag/v0.2.0-beta) for AArch64 Sailfish OS devices. Release 2 passed the Sailfish SDK Harbour validator; core functionality has been tested on a Jolla. Jolla Store approval is separate. Feedback and compatibility reports are welcome.

> **Across 0.3.1-1 (test candidate):** Optional embedded Proton Translate; offline translation remains the default. See [test notes](docs/releases/0.3.1.md).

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

### Optional online translation

Open **Proton Translate (online)** from the main pull-down menu. This opens the official website directly, with normal website storage for sign-in sessions and a fallback to the external browser. Text entered on the website is processed by Proton, not Across. No offline text or history is sent automatically.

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

1. Open the pull-down menu and choose **Settings → Manage languages → Download language packs**.
2. Refresh the catalogue if necessary.
3. Choose two languages and download the available translation directions.
4. Return to the main screen and select your source and target languages.
5. Type or paste text, then tap **Translate**.

You can copy the result, swap languages or save it as a favourite.

### Universal language pack

If you regularly use several languages, open **Settings → Manage languages → Universal language pack** and download the optional M2M-100 model.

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

- Offline translation, text recognition and speech inference run on your device.
- Offline text, recordings and photographs are not automatically sent to any translation service.
- Internet access is used for catalogues, model downloads and the optional Proton Translate website.
- Proton processes information that you choose to submit on its website. Normal website storage may retain your login and other site data. Proton’s sign-out controls end the online session.
- No Across account or personal server is required.
- Saved translations and favourites are stored locally in application storage, not separately encrypted.
- Camera captures use temporary application cache storage. Temporary images are cleaned up when leaving image translation or starting the application.

Sailjail permissions include Internet, Pictures, Camera, Microphone, Audio and WebView access. Internet access lets Across contact model repositories and, when explicitly opened, Proton Translate; those services may receive ordinary request metadata. Camera and Pictures permissions enable the corresponding image features.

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

Feedback from the Sailfish community is especially welcome, including language model availability, translation quality, OCR accuracy, device compatibility and usability.

Please use [GitHub Issues](https://github.com/RevMikeG/harbour-across/issues) to report problems or suggest improvements. Include your Across version, Sailfish OS version, device model and steps to reproduce the problem. Avoid sharing private translation text or photographs in public reports.

## Building from source

Across 0.3.1 (RPM release 1) targets AArch64 Sailfish OS. The reference SDK target is `SailfishOS-5.1.0.11-aarch64`. Use a Linux development computer with the [Sailfish SDK](https://docs.sailfishos.org/Tools/Sailfish_SDK/) and its AArch64 target installed. No access to the original developer's computer is required in principle.

**Build status:** packaging has been tested in a prepared SDK environment. A complete clean-room rebuild of all native dependencies has not yet been verified. The instructions below distinguish the available build steps from the remaining prerequisites; a fresh Git clone by itself cannot currently produce the full RPM.

### Automated bootstrap (experimental)

From the extracted matching full release source archive, with the Sailfish SDK and prerequisites installed, run:

```bash
bash scripts/bootstrap-rpm.sh
```

The script restores the captured dependency sources and attempts native compilation, packaging and validation. It currently stops if the independent shared eSpeak data has not been generated. It is not yet an end-to-end verified clean build. Local test builds record newly compiled Piper library hashes separately from the original release evidence; the public distribution gate remains unchanged.

### 1. Obtain the source

Use an empty directory of your choice. For release reproduction, download the matching `harbour-across-0.3.0-22-source.tar.gz` and `SHA256SUMS` from [GitHub Releases](https://github.com/RevMikeG/harbour-across/releases), when available. Verify the source archive before extracting it:

```bash
sha256sum --ignore-missing -c SHA256SUMS
tar -xzf harbour-across-0.3.0-22-source.tar.gz
cd harbour-across-0.3.0-22-source
```

The release source archive contains the application, upstream source snapshots, dependency archives, external speech adapter build integration and available build provenance. Prefer it to a GitHub-generated source ZIP, which does not contain the native dependency snapshots.

Alternatively, obtain the application checkout for development:

```bash
git clone --branch feature/proton-translate-0.3.1 https://github.com/RevMikeG/harbour-across.git
cd harbour-across
```

### 2. Configure the tools

On Debian or a derivative, install host prerequisites:

```bash
sudo apt update
sudo apt install git curl ca-certificates python3 python3-cairosvg tar unzip
```

Install the Sailfish SDK, add its command-line tools to PATH and install the reference AArch64 target using the SDK manager. Then, from the Across source directory:

```bash
sfdk config target=SailfishOS-5.1.0.11-aarch64
sfdk build-init
sfdk build-shell --maintain zypper install -y libarchive-devel 'pkgconfig(qt5embedwidget)'
sfdk build-shell bash -c 'gcc -dumpmachine; cmake --version; ninja --version; qmake -v; python3 --version; rpmbuild --version'
```

The compiler must report `aarch64-meego-linux-gnu`. Install any missing SDK-side development tools in the target environment before continuing. Do not use the host compiler for Sailfish shared libraries.

### 3. Prepare native source trees

For the matching release source archive, restore the captured source trees into the paths used by the build scripts:

```bash
mkdir -p .build
for dep in bergamot ctranslate2 ct2-sentencepiece ocr-leptonica ocr-tesseract harbour-src whisper.cpp; do
    test -d "upstream/$dep" || exit 1
    test ! -e ".build/$dep" || exit 1
    cp -a "upstream/$dep" ".build/$dep"
done
cp -a upstream/piper .build/piper-aarch64-source
mkdir -p .build/piper-aarch64-deps
cp -a upstream/piper-espeak-ng .build/piper-aarch64-deps/espeak-ng
cp -a upstream/piper-openjtalk .build/piper-aarch64-deps/openjtalk
mkdir -p .build/sherpa-repro/.build/sherpa-aarch64/_deps
cp -a upstream/sherpa-build-integration/. .build/sherpa-repro/
cp -a upstream/sherpa-onnx .build/sherpa-repro/.build/sherpa-onnx
cp -a upstream/sherpa-deps/. .build/sherpa-repro/.build/sherpa-aarch64/_deps/
```

These commands restore source files, not compiled libraries. Run them only once in a fresh extracted archive. The captured upstream trees include local modifications used by the original build.

For a Git-only checkout, the following scripts fetch the pinned translation and OCR sources, but do not yet replace the full release source archive:

```bash
mkdir -p .build
git clone https://github.com/browsermt/bergamot-translator.git .build/bergamot
git -C .build/bergamot checkout --detach 9271618
git -C .build/bergamot submodule update --init --recursive
bash scripts/fetch-ct2.sh
bash scripts/fetch-ocr.sh
bash scripts/fetch-harbour-deps.sh
git clone https://github.com/ggerganov/whisper.cpp.git .build/whisper.cpp
git -C .build/whisper.cpp checkout --detach 4979e04f5dcaccb36057e059bbaed8a2f5288315
```

The Git-only route additionally needs the matching Bzip2 source, Piper source and dependency modifications, Sherpa adapter source/build integration and eSpeak data build inputs. Use the release source archive to obtain those inputs rather than choosing arbitrary upstream versions.

### 4. Compile native engines

Prepare the OCR checksum manifest and launcher assets:

```bash
bash scripts/prepare-ocr-checksums.sh
python3 scripts/render-icons.py
```

Compile the Bergamot and Whisper components in the SDK:

```bash
sfdk build-shell bash scripts/build-sailfish.sh -DCMAKE_POSITION_INDEPENDENT_CODE=ON
sfdk build-shell bash scripts/build-whisper-private.sh
```

The RPM packaging script builds private static Harbour dependencies (including Bzip2), CTranslate2, the private Bergamot adapter, OCR and the built-in eSpeak adapter as required.

The following speech inputs must also be built before packaging:

| Component | Required output |
| --- | --- |
| Sherpa-ONNX | `$ACROSS_SHERPA_ROOT/.build/sherpa-aarch64/liblingua-tts.so` |
| Sherpa dependency source trees | `$ACROSS_SHERPA_ROOT/.build/sherpa-aarch64/_deps/*-src` |
| Shared eSpeak NG data (revision `ed530aa113046142eb5115cf2fc9157854d0ffe1`) | `.build/espeak-data-audit/build-native/espeak-ng-data/` |
| Piper library | `.build/piper-aarch64-local/libpiper.so` |
| Piper adapter | `.build/piper-aarch64-local/libacross-piper.so` |
| Piper PIC static eSpeak library, headers and data | `.build/piper-aarch64-local/espeak_ng-install/` |

See [ONNX Runtime provenance](docs/provenance/onnxruntime-1.28.2.md) for the pinned ONNX Runtime source, original distributor recipe and exact archive/library hashes. The external Sherpa build integration and original build configuration are included in the release source snapshot. Use that integration with its pinned dependency sources. The repository also provides `scripts/build-piper-native.sh` and `scripts/build-piper-adapter.sh` for Piper reconstruction; the former creates a separate reconstruction directory and does not automatically install its outputs into the packaging directory.

**Known clean-build limitations:** the complete Sherpa/eSpeak preparation and Piper staging steps have not been verified as a portable fresh-install sequence. The Piper reconstruction script relocates captured source paths. The bootstrap opts into local test packaging, which records locally rebuilt Piper library hashes separately. The original release hashes and data checks remain unchanged. A portable rebuild workflow must address these issues before a complete from-scratch RPM build can be claimed.

### 5. Build and validate the RPM

After all native inputs above have been built and verified, run from the source directory. Set `ACROSS_SHERPA_ROOT` to the absolute path of the prepared Sherpa build checkout (for the archive layout above, `.build/sherpa-repro`).

```bash
(
set -euo pipefail
export ACROSS_SHERPA_ROOT="$(realpath .build/sherpa-repro)"
test -s "$ACROSS_SHERPA_ROOT/.build/sherpa-aarch64/liblingua-tts.so"
python3 scripts/check-pulley-menus.py
python3 scripts/validate-release-catalogue.py
python3 scripts/generate-voice-identities.py --check

sfdk config target=SailfishOS-5.1.0.11-aarch64
sfdk build-shell env -u ACROSS_DEVELOPMENT_BUILD \
    ACROSS_INTERNAL_PRODUCTION_TEST=1 \
    ACROSS_SHERPA_ROOT="$ACROSS_SHERPA_ROOT" \
    bash scripts/package-ui.sh 2>&1 | tee across-build.log

RPM=".build/rpmbuild-ui/RPMS/aarch64/harbour-across-0.3.1-1.aarch64.rpm"
test -s "$RPM"
sfdk check -s harbour "$RPM"
sfdk check -s rpmlint "$RPM"
sha256sum "$RPM"
)
```

This is the production-catalogue test packaging mode. The repository's current public distribution gate remains in effect. Harbour validation does not establish licence compliance; see [distribution licensing](docs/distribution-licensing.md).

### 6. Install the RPM

Transfer `.build/rpmbuild-ui/RPMS/aarch64/harbour-across-0.3.1-1.aarch64.rpm` to an AArch64 Sailfish OS device and install using the local package installer or, with developer mode enabled:

```bash
devel-su pkcon install-local harbour-across-0.3.1-1.aarch64.rpm
```

Download language and speech models separately from within the app. No developer account, personal server or private network address is needed for application use.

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
