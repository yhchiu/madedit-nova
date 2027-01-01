%define release 1
%define prefix /usr
%define name madedit-nova
%define version 1.0.0


Summary: Text and hex editor with project navigation
Name: %{name}
Version: %{version}
Release: %{release}
License: GPL-2.0-only
Group: Applications/Editors
Source0: %{name}-%{version}.tar.gz
BuildRoot: %{_builddir}/%{name}-%{version}-root

BuildRequires: python3, boost-devel, wxGTK-devel >= 3.4.0

Docdir: %{prefix}/share/doc

%description
MadEdit Nova is a cross-platform text and hex editor built with wxWidgets.
It supports multiple encodings, column editing, project navigation and Git.

%prep
%setup

%build

%configure --with-wx-config="${WX_CONFIG:-${HOME}/wxWidgets/RELEASE/wx-config}"
make

%install
rm -rf $RPM_BUILD_ROOT

%makeinstall

%clean
rm -rf $RPM_BUILD_ROOT


%files
%defattr(-,root,root,0755)
%doc README.md README.zh-TW.md
%{_bindir}/*
%{_datadir}/madedit-nova/*
%{_datadir}/pixmaps/*
%{_datadir}/icons/hicolor/256x256/apps/madedit-nova.png
%{_datadir}/applications/*
%{_datadir}/locale/zh_TW/LC_MESSAGES/madedit-nova.mo
%{_datadir}/locale/zh_CN/LC_MESSAGES/madedit-nova.mo
%{_datadir}/locale/it_IT/LC_MESSAGES/madedit-nova.mo
%{_datadir}/locale/ja_JP/LC_MESSAGES/madedit-nova.mo


%changelog
