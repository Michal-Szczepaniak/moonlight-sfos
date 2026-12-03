Name:       moonlight-sfos

Summary:    Moonlight clienet
Version:    0.1
Release:    1
License:    LICENSE
URL:        http://example.org/
Source0:    %{name}-%{version}.tar.bz2
Requires:   sailfishsilica-qt5 >= 0.10.9
BuildRequires:  pkgconfig(sailfishapp) >= 1.0.2
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  pkgconfig(Qt5OpenGL)
BuildRequires:  pkgconfig(Qt5OpenGLExtensions)
BuildRequires:  pkgconfig(gstreamer-1.0)
BuildRequires:  pkgconfig(gstreamer-video-1.0)
BuildRequires:  pkgconfig(gstreamer-app-1.0)
BuildRequires:  pkgconfig(nemo-gstreamer-interfaces-1.0)
BuildRequires:  pkgconfig(egl)
BuildRequires:  pkgconfig(audioresource-qt)
BuildRequires:  pkgconfig(sdl2)
BuildRequires:  openssl-devel
BuildRequires:  desktop-file-utils
BuildRequires:  pkgconfig(nemonotifications-qt5)
BuildRequires:  cmake

%description
Moonlight client for SailfishOS

%prep
%setup -q -n %{name}-%{version}

%build
%cmake
%make_build

%install
%make_install

rm -rf %{buildroot}%{_includedir}/enet %{buildroot}%{_libdir}/static/libenet.a

desktop-file-install --delete-original         --dir %{buildroot}%{_datadir}/applications                %{buildroot}%{_datadir}/applications/*.desktop

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
