# Lingua

<img src="icons/harbour-lingua.svg" width="96" alt="Lingua launcher icon">

**Native, private, offline translation for Sailfish OS.**

Lingua brings downloadable neural translation models to Sailfish OS through a native Qt Quick / Silica interface. Choose the languages you need, download their models once and translate directly on your phone, even without an internet connection.

No translation account, API key, subscription or cloud inference is required. Lingua does not route translations through English or another intermediate language.

## Development status

**Current tested application: 0.1.0 Alpha8a (AArch64).**  
**Development: Alpha8b — GitHub-hosted optional universal language pack.**

Lingua is an early development project, not yet a production release or a Harbour-approved application. Alpha6e has been reported working on a Jolla device; not every model or hardware configuration has been tested.

## Features

- Native Sailfish Silica interface, launcher icon and application cover.
- On-device neural translation using Bergamot and Marian.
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

## Getting started

Install the AArch64 RPM built for your compatible Sailfish OS device. Open Lingua and use the main pull-down menu:

1. Select **Offline languages**.
2. Tap **Refresh catalogue** to retrieve available models.
3. Choose the first language, then a compatible second language.
4. Download the available direct translation models. If only one direction is published, only that direction is installed.
5. Return to the translation page, select the installed source and target languages and enter or paste your text.
6. Tap **Translate**. Once the models are installed, translation works offline.

Use **Downloaded languages** from the main menu to review storage usage or remove model files. Deleting a direction removes its local model, not the upstream download.

## Language models

Lingua combines the following public model catalogues:

| Source | Status | Model format |
| --- | --- | --- |
| [TranslateLocally](https://translatelocally.com/) | Enabled | Bergamot-compatible archives |
| [OPUS-MT](https://github.com/Helsinki-NLP/OPUS-MT-app) | Enabled | Bergamot-compatible archives |
| [HPLT](https://github.com/hplt-project/bitextor-mt-models) | Enabled | Bergamot-compatible archives |
| [Mozilla Firefox Translations](https://github.com/mozilla/firefox-translations-models) | Enabled for version 3.0 tiny models | Individually verified compressed model components |
| [Tatoeba Translation Challenge](https://github.com/Helsinki-NLP/Tatoeba-Challenge) | Experimental preparation tools | Marian models requiring review/conversion |
| [Meta M2M-100](https://huggingface.co/facebook/m2m100_418M) | Experimental, not in the app | CTranslate2 INT8 conversion planned |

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
python3 scripts/render-icons.py
sfdk build-shell bash scripts/package-ui.sh
```

The packaging script reuses the compiled private Bergamot library when present. To force a rebuild:

```sh
sfdk build-shell env LINGUA_REBUILD_ENGINE=1 bash scripts/package-ui.sh
```

The current application RPM is written to:

```text
.build/rpmbuild-ui/RPMS/aarch64/harbour-lingua-0.1.0-0.6.alpha6e.aarch64.rpm
```

Transfer the RPM to your device and install it locally (developer mode/root access may be required):

```sh
devel-su pkcon install-local harbour-lingua-0.1.0-0.6.alpha6e.aarch64.rpm
```

## Experimental CTranslate2 engine (Alpha7)

The next engine is being developed separately from the working Bergamot application. The goal is to support an optional quantised M2M-100 universal language pack with 100 supported languages and direct multilingual translation.

The initial ARM64 probe uses CTranslate2 v4.6.0, SentencePiece v0.2.0 and a CPU-only Ruy backend. It is not packaged in the Alpha6e RPM and has not yet been validated on the device.

```sh
bash scripts/fetch-ct2.sh
sfdk build-shell bash scripts/build-ct2-probe.sh
```

See [Alpha7 native engine experiment](docs/alpha7-ct2.md) for the standalone probe, model preparation and device benchmarking procedure.

## Roadmap

| Milestone | Scope | Status |
| --- | --- | --- |
| Alpha1–3 | Native UI and isolated Bergamot engine | Implemented |
| Alpha4–5 | Model downloads, language management and local caching | Implemented |
| Alpha6 | Multiple model sources, filtered and alphabetical selectors, storage management | Implemented |
| Alpha7 | Native CTranslate2 ARM64 engine | In development |
| Alpha8 | Optional M2M-100 universal offline pack | Planned |
| Alpha9 | Dual-engine selection and optimisation | Planned |
| Alpha10 | Offline text-to-speech | Planned |
| Alpha11 | Translation history and favourites | Planned |
| Alpha12 | Offline speech recognition | Planned |
| Alpha13 | Camera and image translation | Planned |
| 0.2.0 beta | Broader testing and Harbour compliance | Planned |

The roadmap may change as device performance, model compatibility and packaging requirements become clearer.

## Developer documentation

- [Model repository audit](docs/model-sources.md)
- [Tatoeba / Marian and M2M-100 preparation](docs/alpha6d-experiments.md)
- [Mozilla model preparation](docs/alpha6e-mozilla.md)
- [CTranslate2 ARM64 experiment](docs/alpha7-ct2.md)

## Architecture

The native Qt/Silica interface uses a dedicated translation worker. Bergamot is loaded lazily through a private shared library with a narrow C ABI, keeping its implementation symbols separate from the graphical application. Models are downloaded and stored locally, separately from the RPM. The experimental CTranslate2 library follows the same isolation approach.

## Licence and acknowledgements

The current RPM declares MPL-2.0 and MIT licensing. Upstream libraries and model files carry their own licences; consult their respective notices and model cards. A dedicated repository-level licence file and full redistribution review remain outstanding.

Lingua builds upon the work of the Sailfish OS community, Bergamot, Marian NMT, TranslateLocally, the OPUS-MT team, HPLT, Mozilla and SentencePiece. The experimental universal pack also uses CTranslate2 and Meta's M2M-100 model.

Contributions, model compatibility reports and device test results are welcome through [GitHub Issues](https://github.com/RevMikeG/harbour-lingua/issues).
