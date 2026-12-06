Name: harbour-lingua
Version: 0.3.0
Release: 7
Summary: Native offline translator for Sailfish OS
License: MPL-2.0 AND MIT AND Apache-2.0 AND BSD-2-Clause AND BSD-3-Clause AND Zlib
URL: https://github.com/RevMikeG/harbour-lingua
Source0: %{name}-%{version}.tar.gz
ExclusiveArch: aarch64
Requires: sailfishsilica-qt5
Requires: qt5-qtdeclarative-import-multimedia

%global __provides_exclude_from ^%{_datadir}/%{name}/lib/.*\\.so$

%description
Native offline text, image and speech translator using Bergamot, CTranslate2, Tesseract, Whisper and Sherpa-ONNX. Models are installed separately.

%prep
%setup -q

%build

%install
install -Dm755 harbour-lingua %{buildroot}%{_bindir}/harbour-lingua
install -Dm755 liblingua-engine.so %{buildroot}%{_datadir}/%{name}/lib/liblingua-engine.so
install -Dm755 liblingua-ct2.so %{buildroot}%{_datadir}/%{name}/lib/liblingua-ct2.so
install -Dm755 liblingua-ocr.so %{buildroot}%{_datadir}/%{name}/lib/liblingua-ocr.so
install -Dm755 liblingua-whisper.so %{buildroot}%{_datadir}/%{name}/lib/liblingua-whisper.so
install -Dm755 liblingua-tts.so %{buildroot}%{_datadir}/%{name}/lib/liblingua-tts.so
install -Dm644 harbour-lingua.desktop %{buildroot}%{_datadir}/applications/harbour-lingua.desktop
for size in 86 108 128 172; do
    install -Dm644 icons/$size.png %{buildroot}%{_datadir}/icons/hicolor/${size}x${size}/apps/harbour-lingua.png
done
mkdir -p %{buildroot}%{_datadir}/%{name}
cp -a qml licenses ocr-sha256.txt tts-voices.json %{buildroot}%{_datadir}/%{name}/

%files
%{_bindir}/harbour-lingua
%{_datadir}/applications/harbour-lingua.desktop
%{_datadir}/icons/hicolor/*/apps/harbour-lingua.png
%{_datadir}/%{name}/
