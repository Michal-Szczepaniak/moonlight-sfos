Name:       moonlight-sfos

Summary:    Moonlight client
Version:    0.1
Release:    1
License:    LICENSE
URL:        http://example.org/
Source0:    %{name}-%{version}.tar.bz2
Requires:   sailfishsilica-qt5 >= 0.10.9
Requires:   libkeepalive
Requires:   qt5-qtgraphicaleffects
Requires:   qt5-qtsensors-plugin-sensorfw
BuildRequires:  pkgconfig(sailfishapp) >= 1.0.2
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  pkgconfig(Qt5OpenGL)
BuildRequires:  pkgconfig(Qt5OpenGLExtensions)
BuildRequires:  pkgconfig(Qt5Feedback)
BuildRequires:  pkgconfig(Qt5Sensors)
BuildRequires:  pkgconfig(gstreamer-1.0)
BuildRequires:  pkgconfig(gstreamer-video-1.0)
BuildRequires:  pkgconfig(gstreamer-app-1.0)
BuildRequires:  pkgconfig(nemo-gstreamer-interfaces-1.0)
BuildRequires:  pkgconfig(egl)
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
%attr(4755, root, root) %{_libexecdir}/%{name}/wifi-pin
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%config %{_sysconfdir}/pulse/xpolicy.conf.d/%{name}.conf
%{_datadir}/icons/hicolor/*/apps/%{name}.png
