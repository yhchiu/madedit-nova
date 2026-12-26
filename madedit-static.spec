%define release 1
%define prefix /usr
%define name madedit
%define version 0.2.9


Summary: madedit : wxWidgets based text/hex editor
Name: %{name}
Version: %{version}
Release: %{release}
License: GPL
Vendor: Alston Chen
URL: http://madedit.sourceforge.net/
Group: Applications/Editors
Source0: %{name}-%{version}.tar.gz
Packager: Alston Chen <madedit@gmail.com>
BuildRoot: %{_builddir}/%{name}-%{version}-root

BuildRequires: python3, boost-devel, wxGTK-devel >= 3.4.0

Docdir: %{prefix}/share/doc

%description
MadEdit is a cross-platform Text/Hex Editor.
MadEdit supports many useful functions, e.g. SyntaxHighlightings,
WordWrap, Encodings, Column/Hex Modes.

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
%doc README.txt
%{_bindir}/*
%{_datadir}/madedit/*
%{_datadir}/pixmaps/*
%{_datadir}/applications/*
%{_datadir}/locale/zh_TW/LC_MESSAGES/madedit.mo
%{_datadir}/locale/zh_CN/LC_MESSAGES/madedit.mo
%{_datadir}/locale/it_IT/LC_MESSAGES/madedit.mo
%{_datadir}/locale/ja_JP/LC_MESSAGES/madedit.mo


%changelog
