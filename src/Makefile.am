APP_VERSION = @PACKAGE@-@VERSION@
EMPTY_FILE = .empty-file-${APP_VERSION}

sysconf_namsdir = ${sysconfdir}/nams
sysconf_nams_defenderddir = ${sysconf_namsdir}/defenderd

localstate_logdir = ${localstatedir}/log
localstate_log_namsdir = ${localstate_logdir}/nams
localstate_log_nams_defenderddir = ${localstate_log_namsdir}/defenderd
localstate_libdir = ${localstatedir}/lib
localstate_lib_namsdir = ${localstate_libdir}/nams
localstate_lib_nams_defenderddir = ${localstate_lib_namsdir}/defenderd
localstate_rundir = ${localstatedir}/run
localstate_run_namsdir = ${localstate_rundir}/nams
localstate_run_nams_defenderddir = ${localstate_run_namsdir}/defenderd

noinst_LTLIBRARIES = \
	libdefender.la

bin_PROGRAMS = \
	defenderd

DEFENDERD_CFG_FILE_PATH = ${sysconf_nams_defenderddir}/defenderd.xml.cfg
DEFENDERD_PID_FILE_PATH = ${localstate_run_nams_defenderddir}/defenderd.pid

nodist_localstate_log_nams_defenderd_DATA = \
	${EMPTY_FILE}

nodist_localstate_lib_nams_defenderd_DATA = \
	${EMPTY_FILE}

nodist_localstate_run_nams_defenderd_DATA = \
	${EMPTY_FILE}

#
# TBD: @POSTGRESQL_CPPFLAGS@ should be added to CXXFLAGS_COMMON below once
#      PostgreSQL would be real necessary (proof-of-concept does not uses it)
CXXFLAGS_COMMON = \
	-I${top_srcdir}/include \
	-I../include \
	@BOOST_CPPFLAGS@
LDFLAGS_COMMON = \
	-lpthread \
	@RT_LDFLAG@
LDFLAGS_POSTGRESQL = \
	@POSTGRESQL_LDFLAGS@ \
	@POSTGRESQL_LIBS@
LDFLAGS_BOOST = \
	@BOOST_LDFLAGS@ \
	@BOOST_ASIO_LIB@ \
	@BOOST_PROGRAM_OPTIONS_LIB@ \
	@BOOST_FILESYSTEM_LIB@
defenderd_SOURCES = \
	UDPPacketCollector.cpp \
	DefenderApp.cpp \
	DefenderAppTCP.cpp \
	DefenderAppUDP.cpp \
	SIPProcessor.cpp  \
	DefenderdMain.cpp

defenderd_CXXFLAGS = \
	${CXXFLAGS_COMMON} \
	"-DDEFENDERD_CFG_FILE_PATH=\"${DEFENDERD_CFG_FILE_PATH}\"" \
	"-DDEFENDERD_PID_FILE_PATH=\"${DEFENDERD_PID_FILE_PATH}\"" \
	"-DDEFENDERD_VERSION=\"@VERSION@\""

#
# TBD: @LDFLAGS_POSTGRESQL@ should be added to `defenderd_LDFLAGS` below once
#      PostgreSQL would be real necessary (proof-of-concept does not uses it)
defenderd_LDFLAGS = \
	libdefender.la \
	${LDFLAGS_BOOST} \
	${LDFLAGS_COMMON}

defenderd_DEPENDENCIES = \
	libdefender.la

libdefender_la_CXXFLAGS = \
	${CXXFLAGS_COMMON}

libdefender_la_LDFLAGS = \
	-static

libdefender_la_SOURCES = \
	SIPMessages.cpp \
	SIPParserUnit.cpp \
	cfg-parsers/DBConnectionCfgTools.cpp \
	cfg-parsers/LogCfgTools.cpp \
	cfg-parsers/SIPProcessorCfg.cpp \
	MemoryPoolUnit.cpp \
	Config.cpp \
	AppTools.cpp \
	Daemonize.cpp \
	ForkedLog.cpp \
	Utils.cpp

${EMPTY_FILE}:
	touch "$@"

install-data-hook:
	${RM} "${EMPTY_FILE}"
	if [ -f "${DESTDIR}/${localstate_log_nams_defenderddir}/${EMPTY_FILE}" ]; then ${RM} "${DESTDIR}/${localstate_log_nams_defenderddir}/${EMPTY_FILE}"; fi
	if [ -f "${DESTDIR}/${localstate_lib_nams_defenderddir}/${EMPTY_FILE}" ]; then ${RM} "${DESTDIR}/${localstate_lib_nams_defenderddir}/${EMPTY_FILE}"; fi
	if [ -f "${DESTDIR}/${localstate_run_nams_defenderddir}/${EMPTY_FILE}" ]; then ${RM} "${DESTDIR}/${localstate_run_nams_defenderddir}/${EMPTY_FILE}"; fi

##install-data-hook:
