AC_PREREQ([2.69])
AC_INIT([NAMSDefender],[1.0.4])
AC_CONFIG_HEADERS(include/Defender/DefenderConfigure.h)
AC_CONFIG_MACRO_DIRS([m4])
AM_INIT_AUTOMAKE([foreign tar-ustar subdir-objects -Wno-portability])
LT_INIT([disable-shared])
AX_IS_RELEASE([always])
AX_CHECK_ENABLE_DEBUG([no])
dnl AC_PROG_CC()
AC_PROG_MKDIR_P()
AC_PROG_CXX()
dnl AX_CC_MAXOPT()
dnl AX_GCC_ARCHFLAG()
AX_EXT()
AX_COMPILER_VENDOR()
AX_CXX_COMPILE_STDCXX(23, noext, mandatory)
AX_CXX_HAVE_STL()
dnl AX_CFLAGS_WARN_ALL(shelvar)
AX_CXXFLAGS_WARN_ALL(shelvar)
dnl AX_COMPILER_FLAGS_CXXFLAGS()

AX_APPEND_COMPILE_FLAGS([ \
    -pedantic-errors \
    -pedantic \
    -Wno-unused \
    -Wno-unused-parameter \
    -Wextra \
    -Wall \
    -march=native \
], [CXXFLAGS])

dnl
dnl TBD: the line below should be uncommented once a decision to use
dnl      PostgreSQL would be done
dnl AX_LIB_POSTGRESQL()
AC_CHECK_LIB([rt], [shm_open], [RT_LDFLAG=-lrt])
AC_CHECK_FUNC([syncfs], [AC_DEFINE([HAVE_SYNCFS], [1],
                                   [Define if syncfs exists])])
AX_BOOST_BASE(1.83)
AX_BOOST_ASIO()
AX_BOOST_PROGRAM_OPTIONS()
dnl AX_BOOST_FILESYSTEM()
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

echo "CFLAGS:   [${CFLAGS}]"
echo "CXXFLAGS: [${CXXFLAGS}]"
echo "WARN_CFLAGS: [${WARN_CFLAGS}]"
echo "WARN_CXXFLAGS: [${WARN_CXXFLAGS}]"
echo "SIMD_FLAGS: [${SIMD_FLAGS}]"
echo "CPUEXT_FLAGS: [${CPUEXT_FLAGS}]"
echo "LDFLAGS:  [${LDFLAGS}]"

dnl CXXFLAGS="${CXXFLAGS} ${SIMD_FLAGS} ${CPUEXT_FLAGS}"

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
