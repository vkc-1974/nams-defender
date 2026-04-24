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
