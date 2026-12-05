Name: harbour-lingua
Version: 0.0.1
Release: 0.1.alpha1
Summary: Lingua offline translation engine preview
License: MPL-2.0 AND MIT
URL: https://github.com/RevMikeG/harbour-lingua
Source0: %{name}-%{version}.tar.gz
ExclusiveArch: aarch64

%description
Experimental command-line preview of Lingua's native offline translation engine.
Translation models must be supplied separately.

%prep
%setup -q

%build
# Engine compiled separately using the Sailfish SDK.

%install
install -Dm755 bergamot %{buildroot}%{_bindir}/harbour-lingua-engine
mkdir -p %{buildroot}%{_datadir}/%{name}/licenses
cp -a licenses/. %{buildroot}%{_datadir}/%{name}/licenses/

%files
%{_bindir}/harbour-lingua-engine
%{_datadir}/%{name}/

