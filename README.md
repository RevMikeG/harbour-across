# Lingua

<img src="icons/harbour-lingua.svg" width="96" alt="Lingua launcher icon">

**Native, private, offline translation for Sailfish OS.**

Lingua brings downloadable neural translation models to Sailfish OS through a native Qt Quick / Silica interface. Choose the languages you need, download their models once and translate directly on your phone, even without an internet connection.

No translation account, API key, subscription or cloud inference is required. Lingua does not route translations through English or another intermediate language.

## Development status

**Current tested application: 0.1.0 Alpha11d1 (AArch64).**  
**Development: Alpha11e — OCR rotation, cropping, contrast and checksum verification.**

Lingua is an early development project, not yet a production release or a Harbour-approved application. Alpha8, Alpha9 and Alpha10 have been reported working on a Jolla device; not every model or hardware configuration has been tested.

## Features

- Native Sailfish Silica interface, launcher icon and application cover.
- On-device neural translation using Bergamot/Marian and CTranslate2/M2M-100.
- Asynchronous translation with a responsive interface and cancellation of displayed results.
- Source and target language selection, sorted alphabetically by language name.
- Automatic discovery of direct language pairs from multiple model repositories.
- Filtered second-language selector showing only partners with an available direct model in at least one direction.
- Download both available directions in one action, skipping existing models.
- SHA-256 verification, download progress, safe model extraction and local catalogue caching.
- Downloaded languages page with individual model sizes, total storage use and removal of one or both directions.
- Sailfish remorse timer for model deletion.
- Remembered language selections, clipboard paste/copy, and language swapping that reuses the translated text.
- No external translation service or personal server dependency during normal use.

- Optional universal pack supporting 100 languages and up to 9,900 direct directions.
- GitHub Releases distribution with automatic SHA-256 verification and installation progress (Alpha8b).
- Dedicated-model preference, optional universal preference, and longer segmented translations (Alpha9, tested).

- Optional local translation history (off by default), up to 200 ordinary entries, searchable favourites and individual or bulk deletion (Alpha10a, tested).

## Getting started

Install the AArch64 RPM built for your compatible Sailfish OS device. Open Lingua and use the main pull-down menu:

1. Select **Manage languages**, then **Download language packs**.
2. Tap **Refresh catalogue** to retrieve available models.
3. Choose the first language, then a compatible second language.
4. Download the available direct translation models. If only one direction is published, only that direction is installed.
5. Return to the translation page, select the installed source and target languages and enter or paste your text.
6. Tap **Translate**. Once the models are installed, translation works offline.

Use **Manage languages → Installed language packs** to review storage usage or remove model files. Deleting a direction removes its local model, not the upstream download.

### Universal language pack

Open **Manage languages → Universal language pack** from the pull-down menu and choose **Download universal pack**. The approximately 440 MiB download requires around 1.2 GiB of free storage for installation. Models are distributed through [Lingua Models releases](https://github.com/RevMikeG/lingua-models/releases/tag/m2m100-418m-int8-v1), not a personal server. The release includes conversion provenance and upstream licence notices.

Alpha8 has been reported working on the device. The previously tested local import remains available, subject to Sailjail file access.

By default dedicated models take priority; the universal model is used when no dedicated model is installed. The **Prefer universal model** switch is now in Settings. Model quality varies across languages. Only one engine's model is kept loaded at a time.

### History and favourites

Open **History and favourites** from the translation page's pull-down menu. Automatic history is off by default and can be enabled there. Successful translations are stored on the device, with duplicate entries refreshed and the most recent 200 ordinary entries retained. Favourites are protected from automatic pruning. Use **Add to favourites** on a result to save it explicitly even with history disabled.

Search either original or translated text, filter favourites, tap to restore a saved translation without inference, or use the context menu to copy, favourite or delete. Clear ordinary history without deleting favourites, or delete everything. Turning history off stops future automatic recording; it does not erase existing entries. The history file is local, owner-readable/writable, and not separately encrypted. A 32 MiB storage limit applies to the complete history file.

## Language models

Lingua combines the following public model catalogues:

| Source | Status | Model format |
| --- | --- | --- |
| [TranslateLocally](https://translatelocally.com/) | Enabled | Bergamot-compatible archives |
| [OPUS-MT](https://github.com/Helsinki-NLP/OPUS-MT-app) | Enabled | Bergamot-compatible archives |
| [HPLT](https://github.com/hplt-project/bitextor-mt-models) | Enabled | Bergamot-compatible archives |
| [Mozilla Firefox Translations](https://github.com/mozilla/firefox-translations-models) | Enabled for version 3.0 tiny models | Individually verified compressed model components |
| [Tatoeba Translation Challenge](https://github.com/Helsinki-NLP/Tatoeba-Challenge) | Experimental preparation tools | Marian models requiring review/conversion |
| [Meta M2M-100](https://huggingface.co/facebook/m2m100_418M) | Optional universal pack | CTranslate2 INT8 |

Language availability depends on the upstream catalogues and model compatibility. Some pairs are available in only one direction. A language appearing in the catalogue does not imply that it can translate directly to every other language.

Lingua prefers compact models and retains cached catalogue entries when a repository refresh fails. Mozilla attachments are verified before and after decompression. Model-specific licence and attribution obligations apply independently of the application.

### Privacy

Translation text is processed locally on the phone. Internet access is used to retrieve catalogues and model files; translation text is not submitted to those repositories. Lingua requires the Sailjail Internet permission for these downloads. Once suitable models are installed, no network connection is required for translation.

## Building from source

The current build targets Sailfish OS AArch64 using the Sailfish SDK (development target `SailfishOS-5.1.0.11-aarch64`). Install the SDK and its ARM64 target first.

### Prepare a fresh checkout

On the development host:

```sh
git clone https://github.com/RevMikeG/harbour-lingua.git
cd harbour-lingua

# Debian host dependency for generating launcher icons:
sudo apt install python3-cairosvg
python3 scripts/render-icons.py

# Prepare pinned Bergamot sources and submodules on the host.
mkdir -p .build
git clone https://github.com/browsermt/bergamot-translator.git .build/bergamot
git -C .build/bergamot checkout --detach 9271618
git -C .build/bergamot submodule update --init --recursive

bash scripts/fetch-ct2.sh
bash scripts/fetch-ocr.sh
bash scripts/prepare-ocr-checksums.sh

sfdk config target=SailfishOS-5.1.0.11-aarch64
sfdk build-init
sfdk build-shell --maintain zypper install -y libarchive-devel
```

The SDK target also needs CMake, Ninja, the native Qt/Sailfish development packages and a libarchive build with Zstandard support for Mozilla models. The first Bergamot build is more involved than incremental UI builds; the existing scripts may require SDK-specific dependency adjustments on a clean environment.

```sh
sfdk build-shell bash scripts/build-sailfish.sh -DCMAKE_POSITION_INDEPENDENT_CODE=ON
sfdk build-shell bash scripts/package-ui.sh
```

### Incremental builds

For an existing configured checkout:

```sh
git pull
bash scripts/prepare-ocr-checksums.sh
python3 scripts/render-icons.py
sfdk build-shell bash scripts/package-ui.sh
```

The packaging script reuses the compiled private Bergamot library when present. To force a rebuild:

```sh
sfdk build-shell env LINGUA_REBUILD_ENGINE=1 bash scripts/package-ui.sh
```

The current application RPM is written to:

```text
.build/rpmbuild-ui/RPMS/aarch64/harbour-lingua-0.1.0-0.11.alpha11e.aarch64.rpm
```

Transfer the RPM to your device and install it locally (developer mode/root access may be required):

```sh
devel-su pkcon install-local harbour-lingua-0.1.0-0.11.alpha11e.aarch64.rpm
```

## CTranslate2 engine and model development

CTranslate2 is integrated as a private native library alongside Bergamot. The optional quantised M2M-100 pack provides direct multilingual translation.

The initial ARM64 probe uses CTranslate2 v4.6.0, SentencePiece v0.2.0 and a CPU-only Ruy backend. The initial probe and Alpha8a app integration have been tested on a Jolla. Initial short-sentence cold-load tests took approximately 1.4–1.9 seconds with around 650 MiB peak RSS; these are device-specific observations, not guaranteed performance.

```sh
bash scripts/fetch-ct2.sh
sfdk build-shell bash scripts/build-ct2-probe.sh
```

See [Alpha7 native engine experiment](docs/alpha7-ct2.md) for the standalone probe, model preparation and device benchmarking procedure.

## Alpha11 OCR development

The SDK does not offer Tesseract or Leptonica packages. The experimental build uses Tesseract 5.5.0 and Leptonica 1.85.0, static PIC libraries linked into a private C ABI shared library. Qt will decode images into grayscale buffers; no external image codecs are needed by OCR. The native library has successfully cross-compiled and linked for AArch64. The engine is included in the Alpha11c RPM. The standalone OCR probe and English test fixture are available for device testing.

```sh
bash scripts/fetch-ocr.sh
sfdk build-shell bash scripts/build-ocr-probe.sh
```

Native OCR was tested on a Jolla using the standalone probe. Alpha11c integrates image import, preview, recognition data downloads for 49 languages, editable text and transfer to the translation page. Open Translate from image in the pull-down menu. Models are downloaded over HTTPS from the official tessdata_fast 4.1.0 tag; Alpha11e verifies new downloads against a SHA-256 manifest generated from a local checkout of the upstream tag and bundled into the RPM; existing models remain usable without re-verification. Pictures permission is required for gallery import. Alpha11d adds native QtMultimedia camera capture and an image browser restricted to Pictures, replacing the problematic native picker import. Camera permission is required. Captures use a temporary application cache file. Camera and image import have been reported working. Alpha11d1 makes the recognition selector list both installed and downloadable OCR languages; selecting a missing language explicitly downloads it. The selector fix was confirmed working. Alpha11e adds rotation, drag-to-crop, optional contrast stretching and temporary capture cleanup; these changes await device testing.

## Roadmap

| Milestone | Scope | Status |
| --- | --- | --- |
| Alpha1–3 | Native UI and isolated Bergamot engine | Implemented |
| Alpha4–5 | Model downloads, language management and local caching | Implemented |
| Alpha6 | Multiple model sources, filtered and alphabetical selectors, storage management | Implemented |
| Alpha7 | Native CTranslate2 ARM64 engine | Tested |
| Alpha8 | Optional M2M-100 universal offline pack | Tested |
| Alpha9 | Dual-engine selection and optimisation | Tested |
| Alpha10 | Translation history and favourites | Tested |
| Alpha11 | Camera and image translation | Alpha11d1 tested; Alpha11e refinements pending testing |
| Alpha12 | Offline text-to-speech | Planned |
| Alpha13 | Offline speech recognition | Planned |
| 0.2.0 beta | Broader testing and Harbour compliance | Planned |

The planned implementation order after Alpha9 is Alpha10 (history and favourites), Alpha11 (camera and image translation), Alpha12 (offline text-to-speech), Alpha13 (offline speech recognition), then 0.2.0 beta.

## Developer documentation

- [Model repository audit](docs/model-sources.md)
- [Tatoeba / Marian and M2M-100 preparation](docs/alpha6d-experiments.md)
- [Mozilla model preparation](docs/alpha6e-mozilla.md)
- [CTranslate2 ARM64 experiment](docs/alpha7-ct2.md)

## Architecture

The native Qt/Silica interface uses a dedicated translation worker. Bergamot is loaded lazily through a private shared library with a narrow C ABI, keeping its implementation symbols separate from the graphical application. Models are downloaded and stored locally, separately from the RPM. CTranslate2 follows the same isolation approach and is included in the RPM.

## Licence and acknowledgements

The current RPM declares MPL-2.0 and MIT licensing. Upstream libraries and model files carry their own licences; consult their respective notices and model cards. A dedicated repository-level licence file and full redistribution review remain outstanding.

Lingua builds upon the work of the Sailfish OS community, Bergamot, Marian NMT, TranslateLocally, the OPUS-MT team, HPLT, Mozilla and SentencePiece. The optional universal pack also uses CTranslate2 and Meta's M2M-100 model.

Contributions, model compatibility reports and device test results are welcome through [GitHub Issues](https://github.com/RevMikeG/harbour-lingua/issues).
