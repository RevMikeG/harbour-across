Name: harbour-lingua
Version: 0.1.0
Release: 0.1.alpha1
Summary: Native offline translator for Sailfish OS
License: MPL-2.0 AND MIT
URL: https://github.com/RevMikeG/harbour-lingua
Source0: %{name}-%{version}.tar.gz
ExclusiveArch: aarch64
Requires: sailfishsilica-qt5

%description
Native offline translator using Bergamot. Models are installed separately.

%prep
%setup -q

%build

%install
install -Dm755 harbour-lingua %{buildroot}%{_bindir}/harbour-lingua
install -Dm755 bergamot %{buildroot}%{_bindir}/harbour-lingua-engine
install -Dm644 harbour-lingua.desktop %{buildroot}%{_datadir}/applications/harbour-lingua.desktop
install -Dm644 icons/harbour-lingua.svg %{buildroot}%{_datadir}/icons/hicolor/scalable/apps/harbour-lingua.svg
mkdir -p %{buildroot}%{_datadir}/%{name}
cp -a qml licenses %{buildroot}%{_datadir}/%{name}/

%files
%{_bindir}/harbour-lingua
%{_bindir}/harbour-lingua-engine
%{_datadir}/applications/harbour-lingua.desktop
%{_datadir}/icons/hicolor/scalable/apps/harbour-lingua.svg
%{_datadir}/%{name}/
