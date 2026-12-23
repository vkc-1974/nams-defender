Installation Instructions {#installpage}
=========================

   Copyright (C) 1994-1996, 1999-2002, 2004-2016 Free Software
Foundation, Inc.

   Copying and distribution of this file, with or without modification,
are permitted in any medium without royalty provided the copyright
notice and this notice are preserved.  This file is offered as-is,
without warranty of any kind.

[TOC]

## Prepare build environment

   If you have no autotools (automake/autoconf/libtool) facilities
installed in given project tree (that is usuall if you have got
source code from git repository) you have to do it manually.
Please make sure the following build dependencies are installed:

* automake 1.16 or newer
* autoconf 2.70 or newer
* libtool 2.4.6 or newer
* autoconf-archive
* Boost 1.83 or newer (including Program Options and Unit Test Framework)
* a C++23-capable C++ compiler
* spdlog development files (the default build includes the spdlog benchmark)

Doxygen documentation is optional. To build it, install Doxygen and Graphviz.

  Please consult your Linux distributive manual how to do it or
install enumerated kinds of the software by using of its source
code.

   To get git cloned project autotool ready please run following
instructions:

```
aclocal
libtoolize
autoheader
automake --add-missing
autoconf
```

   After you can configure and build the project. Please refer the
instrutions below.

## Basic Installation

   Briefly, the shell command `./configure && make && make install`
should configure, build, and install this package.  The following
more-detailed instructions are generic; see the `README.md` file for
instructions specific to this package.  Some packages provide this
`INSTALL.md` file but do not implement all of the features documented
below.  The lack of an optional feature in a given package is not
necessarily a bug.  More recommendations for GNU packages can be found
in `Makefile Conventions: (standards)`.

   The `configure` shell script attempts to guess correct values for
various system-dependent variables used during compilation.  It uses
those values to create a `Makefile` in each directory of the package.
It may also create one or more `.h` files containing system-dependent
definitions.  Finally, it creates a shell script `config.status` that
you can run in the future to recreate the current configuration, and a
file `config.log` containing compiler output (useful mainly for
debugging `configure`).

   It can also use an optional file (typically called `config.cache` and
enabled with `--cache-file=config.cache` or simply `-C`) that saves the
results of its tests to speed up reconfiguring.  Caching is disabled by
default to prevent problems with accidental use of stale cache files.

   If you need to do unusual things to compile the package, please try
to figure out how `configure` could check whether to do them, and mail
diffs or instructions to the address given in the `README.md` so they can
be considered for the next release.  If you are using the cache, and at
some point `config.cache` contains results you don't want to keep, you
may remove or edit it.

   The file `configure.ac`is used to create `configure` by a program called
`autoconf`.  You need `configure.ac` if you want to change it or regenerate
`configure` using a newer version of `autoconf`.

   The simplest way to compile this package is:

  1. `cd` to the directory containing the package's source code and type
     `./configure` to configure the package for your system.

     Running `configure` might take a while. While running, it prints
     some messages telling which features it is checking for.

  2. Type `make` to compile the package.

  3. Optionally, type `make check` to run any self-tests that come with
     the package, generally using the just-built uninstalled binaries.

  4. Type `make install` to install the programs and any data files and
     documentation.  When installing into a prefix owned by root, it is
     recommended that the package be configured and built as a regular
     user, and only the `make install` phase executed with root
     privileges.

  5. Optionally, type `make installcheck` to repeat any self-tests, but
     this time using the binaries in their final installed location.
     This target does not install anything.  Running this target as a
     regular user, particularly if the prior `make install` required
     root privileges, verifies that the installation completed
     correctly.

  6. You can remove the program binaries and object files from the
     source code directory by typing `make clean`.  To also remove the
     files that `configure` created (so you can compile the package for
     a different kind of computer), type `make distclean`.  There is
     also a `make maintainer-clean` target, but that is intended mainly
     for the package's developers.  If you use it, you may have to get
     all sorts of other programs in order to regenerate files that came
     with the distribution.

  7. Often, you can also type `make uninstall` to remove the installed
     files again.  In practice, not all packages have tested that
     uninstallation works correctly, even though it is required by the
     GNU Coding Standards.

  8. Some packages, particularly those that use Automake, provide `make
     distcheck`, which can by used by developers to test that all other
     targets like `make install` and `make uninstall` work correctly.
     This target is generally not run by end users.

## Compilers and Options

   Some systems require unusual options for compilation or linking that
the `configure` script does not know about.  Run `./configure --help`
for details on some of the pertinent environment variables.

   You can give `configure` initial values for configuration parameters
by setting variables in the command line or in the environment.  Here is
an example:

```
     ./configure CC=c99 CFLAGS=-g LIBS=-lposix
```

   Note **Defining Variables**, for more details.

## Compiling For Multiple Architectures

   You can compile the package for more than one kind of computer at the
same time, by placing the object files for each architecture in their
own directory.  To do this, you can use GNU `make`.  `cd` to the
directory where you want the object files and executables to go and run
the `configure` script.  `configure` automatically checks for the source
code in the directory that `configure` is in and in `..`.  This is known
as a "VPATH" build.

   With a non-GNU `make`, it is safer to compile the package for one
architecture at a time in the source code directory.  After you have
installed the package for one architecture, use `make distclean` before
reconfiguring for another architecture.

   On MacOS X 10.5 and later systems, you can create libraries and
executables that work on multiple system types--known as "fat" or
"universal" binaries--by specifying multiple `-arch` options to the
compiler but only a single `-arch` option to the preprocessor.  Like
this:

```
     ./configure CC="gcc -arch i386 -arch x86_64 -arch ppc -arch ppc64" \
                 CXX="g++ -arch i386 -arch x86_64 -arch ppc -arch ppc64" \
                 CPP="gcc -E" CXXCPP="g++ -E"
```
   This is not guaranteed to produce working output in all cases, you
may have to build one architecture at a time and combine the results
using the `lipo` tool if you have problems.

## Installation Names

   By default, `make install` installs the package's commands under
`/usr/local/bin`, include files under `/usr/local/include`, etc.  You
can specify an installation prefix other than `/usr/local` by giving
`configure` the option `--prefix=PREFIX`, where `PREFIX` must be an
absolute file name.

   You can specify separate installation prefixes for
architecture-specific files and architecture-independent files.  If you
pass the option `--exec-prefix=PREFIX` to `configure`, the package uses
PREFIX as the prefix for installing programs and libraries.
Documentation and other data files still use the regular prefix.

   In addition, if you use an unusual directory layout you can give
options like `--bindir=DIR` to specify different values for particular
kinds of files.  Run `configure --help` for a list of the directories
you can set and what kinds of files go in them.  In general, the default
for these options is expressed in terms of `${prefix}`, so that
specifying just `--prefix` will affect all of the other directory
specifications that were not explicitly provided.

   The most portable way to affect installation locations is to pass the
correct locations to `configure`; however, many packages provide one or
both of the following shortcuts of passing variable assignments to the
`make install` command line to change installation locations without
having to reconfigure or recompile.

   The first method involves providing an override variable for each
affected directory.  For example, `make install prefix=/alternate/directory`
will choose an alternate location for all directory configuration variables
that were expressed in terms of `${prefix}`.  Any directories that were
specified during `configure`, but not in terms of `${prefix}`, must each
be overridden at install time for the entire installation to be relocated.
The approach of makefile variable overrides for each directory variable is
required by the GNU Coding Standards, and ideally causes no recompilation.
However, some platforms have known limitations with the semantics of shared
libraries that end up requiring recompilation when using this method,
particularly noticeable in packages that use GNU Libtool.

   The second method involves providing the `DESTDIR` variable.  For
example, `make install DESTDIR=/alternate/directory` will prepend
`/alternate/directory` before all installation names.  The approach of
`DESTDIR` overrides is not required by the GNU Coding Standards, and
does not work on platforms that have drive letters.  On the other hand,
it does better at avoiding recompilation issues, and works well even
when some directory options were not specified in terms of `${prefix}`
at `configure` time.

## Optional Features

   If the package supports it, you can cause programs to be installed
with an extra prefix or suffix on their names by giving `configure` the
option `--program-prefix=PREFIX` or `--program-suffix=SUFFIX`.

   Some packages pay attention to `--enable-FEATURE` options to
`configure`, where FEATURE indicates an optional part of the package.
They may also pay attention to `--with-PACKAGE` options, where PACKAGE
is something like `gnu-as` or `x` (for the X Window System).  The
`README.md` should mention any `--enable-` and `--with-` options that the
package recognizes.

   For packages that use the X Window System, `configure` can usually
find the X include and library files automatically, but if it doesn't,
you can use the `configure` options `--x-includes=DIR` and
`--x-libraries=DIR` to specify their locations.

   Some packages offer the ability to configure how verbose the
execution of `make` will be.  For these packages, running
`./configure --enable-silent-rules` sets the default to minimal output,
which can be overridden with `make V=1`; while running
`./configure --disable-silent-rules` sets the default to verbose, which can be
overridden with `make V=0`.

## Particular systems

   On HP-UX, the default C compiler is not ANSI C compatible.  If GNU CC
is not installed, it is recommended to use the following options in
order to use an ANSI C compiler:

```
     ./configure CC="cc -Ae -D_XOPEN_SOURCE=500"
```

and if that doesn't work, install pre-built binaries of GCC for HP-UX.

   HP-UX `make` updates targets which have the same time stamps as their
prerequisites, which makes it generally unusable when shipped generated
files such as `configure` are involved.  Use GNU `make` instead.

   On OSF/1 a.k.a. Tru64, some versions of the default C compiler cannot
parse its `<wchar.h>` header file.  The option `-nodtk` can be used as a
workaround.  If GNU CC is not installed, it is therefore recommended to
try

```
     ./configure CC="cc"
```

and if that doesn't work, try

```
     ./configure CC="cc -nodtk"
```

   On Solaris, don't put `/usr/ucb` early in your `PATH`.  This
directory contains several dysfunctional programs; working variants of
these programs are available in `/usr/bin`.  So, if you need `/usr/ucb`
in your `PATH`, put it _after_ `/usr/bin`.

   On Haiku, software installed for all users goes in `/boot/common`,
not `/usr/local`.  It is recommended to use the following options:

```
     ./configure --prefix=/boot/common
```

## Specifying the System Type

   There may be some features `configure` cannot figure out
automatically, but needs to determine by the type of machine the package
will run on.  Usually, assuming the package is built to be run on the
_same_ architectures, `configure` can figure that out, but if it prints
a message saying it cannot guess the machine type, give it the
`--build=TYPE` option.  TYPE can either be a short name for the system
type, such as `sun4`, or a canonical name which has the form:

```
     CPU-COMPANY-SYSTEM
```

where SYSTEM can have one of these forms:

```
     OS
     KERNEL-OS
```

   See the file `config.sub` for the possible values of each field.  If
`config.sub` isn't included in this package, then this package doesn't
need to know the machine type.

   If you are _building_ compiler tools for cross-compiling, you should
use the option `--target=TYPE` to select the type of system they will
produce code for.

   If you want to _use_ a cross compiler, that generates code for a
platform different from the build platform, you should specify the
"host" platform (i.e., that on which the generated programs will
eventually be run) with `--host=TYPE`.

## Sharing Defaults

   If you want to set default values for `configure` scripts to share,
you can create a site shell script called `config.site` that gives
default values for variables like `CC`, `cache_file`, and `prefix`.
`configure` looks for `PREFIX/share/config.site` if it exists, then
`PREFIX/etc/config.site` if it exists.  Or, you can set the
`CONFIG_SITE` environment variable to the location of the site script.
A warning: not all `configure` scripts look for a site script.

## Defining Variables

   Variables not defined in a site shell script can be set in the
environment passed to `configure`.  However, some packages may run
configure again during the build, and the customized values of these
variables may be lost.  In order to avoid this problem, you should set
them in the `configure` command line, using `VAR=value`.  For example:

```
     ./configure CC=/usr/local2/bin/gcc
```

causes the specified `gcc` to be used as the C compiler (unless it is
overridden in the site shell script).

Unfortunately, this technique does not work for `CONFIG_SHELL` due to an
Autoconf limitation.  Until the limitation is lifted, you can use this
workaround:

```
     CONFIG_SHELL=/bin/bash ./configure CONFIG_SHELL=/bin/bash
```

## 'configure' Invocation

   `configure` recognizes the following options to control how it
operates.

```
Configuration:
  -h, --help              display this help and exit
      --help=short        display options specific to this package
      --help=recursive    display the short help of all the included packages
  -V, --version           display version information and exit
  -q, --quiet, --silent   do not print `checking ...` messages
      --cache-file=FILE   cache test results in FILE [disabled]
  -C, --config-cache      alias for `--cache-file=config.cache`
  -n, --no-create         do not create output files
      --srcdir=DIR        find the sources in DIR [configure dir or `..`]

Installation directories:
  --prefix=PREFIX         install architecture-independent files in PREFIX
                          [/usr/local]
  --exec-prefix=EPREFIX   install architecture-dependent files in EPREFIX
                          [PREFIX]
```

By default, `make install` will install all the files in
`/usr/local/bin`, `/usr/local/lib` etc.  You can specify
an installation prefix other than `/usr/local` using `--prefix`,
for instance `--prefix=$HOME`.

For better control, use the options below.

Fine tuning of the installation directories:
```
  --bindir=DIR            user executables [EPREFIX/bin]
  --sbindir=DIR           system admin executables [EPREFIX/sbin]
  --libexecdir=DIR        program executables [EPREFIX/libexec]
  --sysconfdir=DIR        read-only single-machine data [PREFIX/etc]
  --sharedstatedir=DIR    modifiable architecture-independent data [PREFIX/com]
  --localstatedir=DIR     modifiable single-machine data [PREFIX/var]
  --libdir=DIR            object code libraries [EPREFIX/lib]
  --includedir=DIR        C header files [PREFIX/include]
  --oldincludedir=DIR     C header files for non-gcc [/usr/include]
  --datarootdir=DIR       read-only arch.-independent data root [PREFIX/share]
  --datadir=DIR           read-only architecture-independent data [DATAROOTDIR]
  --infodir=DIR           info documentation [DATAROOTDIR/info]
  --localedir=DIR         locale-dependent data [DATAROOTDIR/locale]
  --mandir=DIR            man documentation [DATAROOTDIR/man]
  --docdir=DIR            documentation root [DATAROOTDIR/doc/namsdefender]
  --htmldir=DIR           html documentation [DOCDIR]
  --dvidir=DIR            dvi documentation [DOCDIR]
  --pdfdir=DIR            pdf documentation [DOCDIR]
  --psdir=DIR             ps documentation [DOCDIR]
```

Program names:
```
  --program-prefix=PREFIX            prepend PREFIX to installed program names
  --program-suffix=SUFFIX            append SUFFIX to installed program names
  --program-transform-name=PROGRAM   run sed PROGRAM on installed program names
```

System types:
```
  --build=BUILD     configure for building on BUILD [guessed]
  --host=HOST       cross-compile to build programs to run on HOST [BUILD]
```

Optional Features:
```
  --disable-option-checking  ignore unrecognized --enable/--with options
  --disable-FEATURE       do not include FEATURE (same as --enable-FEATURE=no)
  --enable-FEATURE[=ARG]  include FEATURE [ARG=yes]
  --enable-silent-rules   less verbose build output (undo: "make V=1")
  --disable-silent-rules  verbose build output (undo: "make V=0")
  --enable-debug=[yes/info/profile/no]
                          compile with debugging
  --enable-shared[=PKGS]  build shared libraries [default=no]
  --enable-static[=PKGS]  build static libraries [default=yes]
  --enable-fast-install[=PKGS]
                          optimize for fast installation [default=yes]
  --enable-dependency-tracking
                          do not reject slow dependency extractors
  --disable-dependency-tracking
                          speeds up one-time build
  --disable-libtool-lock  avoid locking (might break parallel builds)
  --disable-doxygen-doc   don't generate any doxygen documentation
  --disable-doxygen-dot   don't generate graphics for doxygen documentation
  --enable-doxygen-man    generate doxygen manual pages
  --enable-doxygen-rtf    generate doxygen RTF documentation
  --enable-doxygen-xml    generate doxygen XML documentation
  --enable-doxygen-chm    generate doxygen compressed HTML help documentation
  --enable-doxygen-chi    generate doxygen separate compressed HTML help index
                          file
  --disable-doxygen-html  don't generate doxygen plain HTML documentation
  --enable-doxygen-ps     generate doxygen PostScript documentation
  --enable-doxygen-pdf    generate doxygen PDF documentation
```

Optional Packages:
```
  --with-PACKAGE[=ARG]    use PACKAGE [ARG=yes]
  --without-PACKAGE       do not use PACKAGE (same as --with-PACKAGE=no)
  --with-pic[=PKGS]       try to use only PIC/non-PIC objects [default=use
                          both]
  --with-aix-soname=aix|svr4|both
                          shared library versioning (aka "SONAME") variant to
                          provide on AIX, [default=aix].
  --with-gnu-ld           assume the C compiler uses GNU ld [default=no]
  --with-sysroot[=DIR]    Search for dependent libraries within DIR (or the
                          compiler's sysroot if not specified).
  --with-boost[=ARG]      use Boost library from a standard location
                          (ARG=yes), from the specified location (ARG=<path>),
                          or disable it (ARG=no) [ARG=yes]
  --with-boost-libdir=LIB_DIR
                          Force given directory for boost libraries. Note that
                          this will override library path detection, so use
                          this parameter only if default library detection
                          fails and you know exactly where your boost
                          libraries are located.
  --with-boost-asio[=special-lib]
                          use the ASIO library from boost - it is possible to
                          specify a certain library for the linker e.g.
                          --with-boost-asio=boost_system-gcc41-mt-1_34
  --with-boost-program-options[=special-lib]
                          use the program options library from boost - it is
                          possible to specify a certain library for the linker
                          e.g.
                          --with-boost-program-options=boost_program_options-gcc-mt-1_33_1
  --with-boost-filesystem[=special-lib]
                          use the Filesystem library from boost - it is
                          possible to specify a certain library for the linker
                          e.g. --with-boost-filesystem=boost_filesystem-gcc-mt
  --with-boost-unit-test-framework[=special-lib]
                          use the Unit_Test_Framework library from boost - it
                          is possible to specify a certain library for the
                          linker e.g.
                          --with-boost-unit-test-framework=boost_unit_test_framework-gcc
```

Some influential environment variables:
```
  CC          C compiler command
  CFLAGS      C compiler flags
  LDFLAGS     linker flags, e.g. -L<lib dir> if you have libraries in a
              nonstandard directory <lib dir>
  LIBS        libraries to pass to the linker, e.g. -l<library>
  CPPFLAGS    (Objective) C/C++ preprocessor flags, e.g. -I<include dir> if
              you have headers in a nonstandard directory <include dir>
  LT_SYS_LIBRARY_PATH
              User-defined run-time library search path.
  CPP         C preprocessor
  CXX         C++ compiler command
  CXXFLAGS    C++ compiler flags
  CXXCPP      C++ preprocessor
  DOXYGEN_PAPER_SIZE
              a4wide (default), a4, letter, legal or executive
```

Use these variables to override the choices made by `configure` or to help
it to find libraries and programs with nonstandard names/locations.

## Legacy CentOS 7 / RHEL 7 build notes (obsolete)

> These instructions describe an older C++11/Boost 1.69 version and do not apply to the current source, which requires C++23 and Boost 1.83 or newer. For current Fedora 44 setup and commands, see the build section in `README.md`.

    NAMS Defender's historical CentOS 7 / RHEL 7 build used a C++11 compiler
    (GCC 4.8.5) and Boost 1.69 from EPEL. Those dependencies cannot build the
    current C++23 source.

The remaining commands and RPM paths in this section are retained as historical references only. Do not use them to install or build the current source; use the Fedora 44 instructions in `README.md` instead.

The historical build required the EPEL repository to be enabled as follows:

sudo yum install epel-release.noarch

After you can set up all software components needed to build and install NAMS
Defender software:

```
sudo yum install \
     gcc-c++ gcc \
     glibc-devel \
     make autoconf libtool automake autoconf-archive \
     boost169 boost169-devel \
     boost169-atomic boost169-chrono boost169-date-time \
     boost169-filesystem \
     dia graphviz doxygen \
     rpm-build \
     shadow-utils coreutils
```

To build NAMS defender from source code please follow the instructions described
above. Very briefly:

* configure NAMSDefender (please keep in mind that NASM defender requires boost-1.69
  and above; now EPEL software repository provides boost-1.69 but it may be changed
  in the future); be sure you pass options to use proper boost library release, for
  example:

```
  CXXFLAGS="-I/usr/include/boost169 -fPIC -pipe -pedantic" \
    ./configure \
         --with-boost-libdir=/usr/lib64/boost169 \
         --enable-debug=no \
         --prefix=${HOME}/namsdefender-root

```

* build NAMS defender:

```
  make -j4
```

* run unit tests (it really takes quite much of the time):

```
  make install-check
```

* build documentation:

```
  make doxygen-doc
```

* install binaries to ${HOME}/namsdefender-root directory:

```
  make install
```
If you would like to get RPM packages please follow the instructions below:

* RPM specifification is generated when `configure` scrupt is running

* prepare distributable tarball:

```
  make dist
```

* build RPM packages (please keep in mind that software package version can be
  changed in future releases):

```
  rpmbuild -ta namsdefender-1.0.0.tar.gz
```

* if you would like to skeep running unit tests use NAMS_DEFENDERD_RPM_SKIP_TESTS
  environment variable like below:

```
  NAMS_DEFENDERD_RPM_SKIP_TESTS=y rpmbuild -ta namsdefender-1.0.0.tar.gz
```

* `rpmbuild` builds following binary packages you can use to redistribute NAMS
  Defender software (please keep in mind software version can be changed in
  future releases):

  * Release information:
  
    `${HOME}/rpmbuild/RPMS/x86_64/namsdefender-1.0.0-1.el7.x86_64.rpm`

  * Documenation:
  
    `${HOME}/rpmbuild/RPMS/x86_64/namsdefender-docs-1.0.0-1.el7.x86_64.rpm`

  * NAMS Defender daemon (service) with `systemd` integration

    `${HOME}/rpmbuild/RPMS/x86_64/namsdefender-server-1.0.0-1.el7.x86_64.rpm`

  * Debug information (can be useful for core files examination):

    `${HOME}/rpmbuild/RPMS/x86_64/namsdefender-debuginfo-1.0.0-1.el7.x86_64.rpm`

  * source code RPM package, can be used to rebuild NAMS Defender from source
    code:

    `${HOME}/rpmbuild/SRPMS/namsdefender-1.0.0-1.el7.src.rpm`

To install NAMS Defender from RPM package you can use following instruction:

```
  sudo yum install \
    ${HOME}/rpmbuild/RPMS/x86_64/namsdefender-1.0.0-1.el7.x86_64.rpm \
    ${HOME}/rpmbuild/RPMS/x86_64/namsdefender-server-1.0.0-1.el7.x86_64.rpm
```

Documentation package is an optional and is intended for the persons who wanted
to get known what is "under the hood"

## Systemd integration

Please consult `Systemd - System and Device Manager` documentation to be familiar
with it enough.
Very biefly:

* enable NAMS Defender service:

```
  sudo systemctl enable defenderd.service
```

* disable NAMS Defender service:

```
  sudo systemctl disable defenderd.service
```

* check NAMS Defender service state:

```
  sudo systemctl status defenderd.service
```

* start NAMS Defender service running:

```
  sudo systemctl start defenderd.service
```

* stop NAMS Defender service:

```
  sudo systemctl stop defenderd.service
```
