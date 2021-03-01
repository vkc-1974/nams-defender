AC_PREREQ([2.69])
AC_INIT([NAMSDefender],[1.0.3])
AC_CONFIG_HEADERS(include/Defender/DefenderConfigure.h)
AC_CONFIG_MACRO_DIRS([m4])
AM_INIT_AUTOMAKE([foreign tar-ustar subdir-objects -Wno-portability])
AX_CHECK_ENABLE_DEBUG([no])
AX_IS_RELEASE(always)
LT_INIT([disable-shared])
AC_PROG_CC()
AC_PROG_CXX()
AC_PROG_MKDIR_P()
AX_CXX_COMPILE_STDCXX(11, noext, mandatory)
dnl
dnl NOTE: as Centos 7 is considered as a destination system it seems to be
dnl       quite good to use c++-11 to use g++-4.8 available there and not
dnl       to set up extra compoler
dnl
dnl AX_CXX_COMPILE_STDCXX(14, noext, optional)
dnl AX_CXX_COMPILE_STDCXX(17, noext, optional)
AX_CXX_HAVE_STL()
AX_CFLAGS_WARN_ALL(shelvar)
AX_CXXFLAGS_WARN_ALL(shelvar)
dnl
dnl TBD: the line below should be uncommented once a decision to use
dnl      PostgreSQL would be done
dnl AX_LIB_POSTGRESQL()
AC_CHECK_LIB([rt], [shm_open], [RT_LDFLAG=-lrt])
AC_CHECK_FUNC([syncfs], [AC_DEFINE([HAVE_SYNCFS], [1],
                                   [Define if syncfs exists])])
AX_BOOST_BASE(1.69)
AX_BOOST_ASIO()
AX_BOOST_PROGRAM_OPTIONS()
AX_BOOST_FILESYSTEM()
AX_BOOST_UNIT_TEST_FRAMEWORK()
DX_DOXYGEN_FEATURE(ON)
DX_DOT_FEATURE(ON)
DX_HTML_FEATURE(ON)
DX_CHM_FEATURE(OFF)
DX_CHI_FEATURE(OFF)
DX_MAN_FEATURE(OFF)
DX_RTF_FEATURE(OFF)
DX_XML_FEATURE(OFF)
DX_PDF_FEATURE(OFF)
DX_PS_FEATURE(OFF)
DX_INIT_DOXYGEN([defender], Doxyfile, docs)

DEFENDERD_UID=defenderd
DEFENDERD_GID=defenderd
CHANGELOG=ChangeLog
PROJECT_NAME="NAMS Defender Daemon"
PROJECT_BRIEF="NAMS Defender POC"

AC_DEFUN([AX_SET_LIBRARY_VERSION], [
    AC_ARG_VAR([$1][_VERSION_CURRENT], [Library $1 version 'current' part])
    AC_ARG_VAR([$1][_VERSION_RELEASE], [Library $1 version 'release' part])
    AC_ARG_VAR([$1][_VERSION_AGE], [Library $1 version 'age' part])
   _current=$2
   _release=$3
   _age=$4
   _version=""
   _version_info_flag=""
   AS_IF([test -n $_current],
         [_version=$_current],
         [_release=""
          _age=""])
   AS_IF([test -n $_release],
         [_version="$_version:$_release"],
         [_age=""])
   AS_IF([test -n $_age],
         [_version="$_version:$_age"])
   AS_IF([test -n $_version],
         [_version_info_flag="-version-info $_version"])
   [$1][_VERSION_CURRENT]="$_current"
   [$1][_VERSION_RELEASE]="$_release"
   [$1][_VERSION_AGE]="$_age"
   AC_SUBST([$1][_VERSION], [$_version])
   AC_SUBST([$1][_LIBTOOL_VERSION_INFO], [$_version_info_flag])
   AC_MSG_NOTICE([[$1] Library version (c:r:a): $[$1][_VERSION]])
   AC_MSG_NOTICE([Version info applied to [$1] library: $[$1][_LIBTOOL_VERSION_INFO]])
])

AC_DEFUN([AX_SET_LIBRARY_RELEASE], [
   AC_ARG_VAR([$1][_RELEASE], [Release applied to $1 library])
   _release=$2
   _release_flag=""
   AS_IF([test -n $_release],
         [_release_flag="-release $_release"])
   [$1][_RELEASE]="$_release"
   AC_SUBST([$1][_LIBTOOL_RELEASE], [$_release_flag])
   AC_MSG_NOTICE([Release of [$1]: $[$1][_RELEASE]])
   AC_MSG_NOTICE([Release flag applied to [$1]: $[$1][_LIBTOOL_RELEASE]])
])

dnl AX_SET_LIBRARY_VERSION(NAMS_DEFENDER, 14, 77, 3)
dnl AX_SET_LIBRARY_RELEASE(NAMS_DEFENDER, 10.1.2)

DEFENDERD_LOG_DIR=${localstatedir}/log/nams/defenderd
TOP_SRCDIR=${ac_abs_confdir}
TOP_BUILDDIR=${ac_pwd}

AC_SUBST([RT_LDFLAG], [$RT_LDFLAG])
AC_SUBST([DEFENDERD_UID], [$DEFENDERD_UID])
AC_SUBST([DEFENDERD_GID], [$DEFENDERD_GID])
AC_SUBST([PROJECT_NAME], [$PROJECT_NAME])
AC_SUBST([PROJECT_BRIEF], [$PROJECT_BRIEF])
AC_SUBST([DEFENDERD_LOG_DIR], [$DEFENDERD_LOG_DIR])
AC_SUBST([TOP_SRCDIR], [$TOP_SRCDIR])
AC_SUBST([TOP_BUILDDIR], [$TOP_BUILDDIR])
AC_SUBST_FILE([CHANGELOG])

AC_CONFIG_FILES([${PACKAGE_NAME}.spec
                 Makefile
                 systemd/Makefile
                 etc/Makefile
                 src/Makefile
                 include/Makefile
                 test/Makefile
                 bench/Makefile
                 tmpfiles.d/Makefile
                 Doxyfile])
AC_OUTPUT
