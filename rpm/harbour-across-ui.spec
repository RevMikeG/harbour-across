Name: harbour-across
Version: 0.3.1
Release: 2
Summary: Native offline-first translator for Sailfish OS
License: GPL-3.0-or-later AND MPL-2.0 AND MIT AND Apache-2.0 AND BSD-2-Clause AND BSD-3-Clause AND Zlib AND CC-BY-3.0
URL: https://github.com/RevMikeG/harbour-across
Source0: %{name}-%{version}.tar.gz
ExclusiveArch: aarch64
Requires: sailfishsilica-qt5
Requires: qt5-qtdeclarative-import-multimedia
Requires: sailfish-components-webview-qt5

%global __provides_exclude_from ^%{_datadir}/%{name}/lib/.*\\.so$

%global __requires_exclude ^libpiper[.]so.*$

%description
Native offline text, image and speech translator for Sailfish OS.
Uses Bergamot, CTranslate2, Tesseract, Whisper, Sherpa-ONNX and Piper.
Translation and speech models are installed separately.
Optional online translation opens the Proton Translate website.

%prep
%setup -q

%build

%install
install -Dm755 harbour-across %{buildroot}%{_bindir}/harbour-across
install -Dm755 libacross-engine.so %{buildroot}%{_datadir}/%{name}/lib/libacross-engine.so
install -Dm755 libacross-ct2.so %{buildroot}%{_datadir}/%{name}/lib/libacross-ct2.so
install -Dm755 libacross-ocr.so %{buildroot}%{_datadir}/%{name}/lib/libacross-ocr.so
install -Dm755 libacross-whisper.so %{buildroot}%{_datadir}/%{name}/lib/libacross-whisper.so
install -Dm755 libacross-tts.so %{buildroot}%{_datadir}/%{name}/lib/libacross-tts.so
install -Dm755 libpiper.so %{buildroot}%{_datadir}/%{name}/lib/libpiper.so
install -Dm755 libacross-piper.so %{buildroot}%{_datadir}/%{name}/lib/libacross-piper.so
install -Dm755 libacross-espeak.so %{buildroot}%{_datadir}/%{name}/lib/libacross-espeak.so
install -Dm644 harbour-across.desktop %{buildroot}%{_datadir}/applications/harbour-across.desktop
for size in 86 108 128 172; do
    install -Dm644 icons/$size.png %{buildroot}%{_datadir}/icons/hicolor/${size}x${size}/apps/harbour-across.png
done
mkdir -p %{buildroot}%{_datadir}/%{name}
cp -a qml licenses ocr-sha256.txt tts-voices.json tts-legacy-voices.json espeak-ng-data piper-espeak-ng-data %{buildroot}%{_datadir}/%{name}/
mkdir -p %{buildroot}%{_datadir}/%{name}/espeak-fallback
ln -s ../piper-espeak-ng-data %{buildroot}%{_datadir}/%{name}/espeak-fallback/espeak-ng-data

%files
%{_bindir}/harbour-across
%{_datadir}/applications/harbour-across.desktop
%{_datadir}/icons/hicolor/*/apps/harbour-across.png
%{_datadir}/%{name}/

%changelog
* Sun Dec 27 2026 Mike Green - 0.3.1-2
- Load Sailfish WebView via its QML runtime plugin only.
- Avoid the Gecko libxul.so dependency during application startup.
* Sun Dec 27 2026 Mike Green - 0.3.1-1
- Add optional embedded Proton Translate with normal website storage.
- Retain offline translation as default and provide a browser fallback.
- Move language management into Settings; retain four main pulley items.
- Clarify offline and online privacy; internal test candidate.
* Sat Dec 12 2026 Mike Green - 0.3.0-22
- Refine native translation, image and speech interfaces.
- Limit main pulley menu to four actions and move About into Settings.
* Fri Dec 11 2026 Mike Green - 0.3.0-21
- Prepare the plain 0.3.0 public-facing version and updated licence acknowledgements.
- Retain reviewed catalogues, existing native engines and distribution safeguards.
* Thu Dec 10 2026 Mike Green - 0.3.0-17
- Prepare Beta 1 candidate with restricted neural download catalogue.
- Retain multilingual offline speech and installed voice compatibility.
- Retain internal production-mode distribution gate pending source review.
* Wed Dec 09 2026 Mike Green - 0.3.0-16.1
- Package reviewed neural downloads and built-in offline speech fallback.
- Preserve distinct phonemization data while sharing identical files.
- Remove empty notice placeholders; retain original upstream licence texts.
- Internal release candidate pending distribution clearance.
* Tue Dec 08 2026 Mike Green - 0.3.0-14
- Add experimental native Piper 1.9.0 speech synthesis.
- Add modern Piper voice pack support.
- Retain legacy Sherpa speech synthesis.
- Select speech engine from verified voice manifests.
- Cache active Piper voice for faster synthesis.
- Restrict native Piper exported symbols.
- Add separate Piper phonemization data.
- Retain public distribution safeguards.
* Tue Dec 08 2026 Mike Green - 0.3.0-13
- Add shared-data neural voice packs.
- Verify voice manifest file checksums.
- Retain installed legacy voice recognition.
* Tue Dec 08 2026 Mike Green - 0.3.0-12
- Add independently generated shared eSpeak NG data.
- Verify shared data checksums during packaging.
- Preserve upstream data licence notices.
- Add controlled shared phonemization data testing.
- Pin Whisper and Tesseract model download revisions.
- Retain existing neural voice installations.
- Retain public distribution safeguards.
* Tue Dec 08 2026 Mike Green - 0.3.0-11
- Preserve ONNX Runtime upstream licences and third-party notices.
- Record original ONNX Runtime build and source provenance.
- Extend corresponding source collection.
- Preserve Leptonica redistribution notices.
- Add original application source licence headers.
- Document intended MPL and GPL combined-work distribution.
- Retain public distribution safeguards.
- No intended changes to translation or speech functionality.
* Sun Dec 06 2026 Mike Green - 0.3.0-10
- Add individual neural voice licensing information.
- Add voice attribution and archive checksum details.
- Expand application licensing acknowledgements.
- Update repository references following rename to Across.
- Retain all existing offline translation functionality.
* Sun Dec 06 2026 Mike Green - 0.3.0-9
- Internal Alpha 9 release engineering.
- Update provisional licensing metadata.
- Improve third-party licensing documentation.
- No intended changes to application functionality.
