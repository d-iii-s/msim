Summary: A virtual machine simulator based on a MIPS R4000 and RISC-V processor
Name: {{{ git_name name="msim-git" }}}
Version: {{{ git_version lead=3.3.0 }}}
Release: 0%{?dist}
License: GPLv2+
Group: Development/Tools
URL: https://d3s.mff.cuni.cz/software/msim/
VCS: {{{ git_dir_vcs }}}
Source: {{{ git_dir_pack }}}
Requires: readline

BuildRequires: gcc, readline-devel

%description
MSIM is a light-weight simulator of computers with MIPS R4000
and RISC-V processors.
It is used for education and research purposes, mainly to teach the construction
and implementation of operating systems. MSIM is distributed with source code under
the GNU GPL license to allow users to modify it and works in most POSIX-compliant
environments (mainly GNU/Linux and Mac OS X, but it can also be compiled in Cygwin
or MinGW on Windows). MSIM has a simple terminal-style user interface.

%global debug_package %{nil}
%define pkgdocdir %{_datadir}/doc/%{name}-%{version}

%prep
{{{ git_setup_macro dir_name="msim" }}}

%build
./configure --prefix=%{_prefix}
make

%install
rm -rf $RPM_BUILD_ROOT

make install DESTDIR=$RPM_BUILD_ROOT

%files
%defattr(-,root,root)
%{_bindir}/msim

%changelog
