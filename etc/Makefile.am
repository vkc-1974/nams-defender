SYSCONFDIR = ${sysconfdir}
LOCALSTATEDIR = ${localstatedir}
BINDIR = ${bindir}

DEFENDERD_USER_ACCOUNT = @DEFENDERD_UID@
DEFENDERD_GROUP_ACCOUNT = @DEFENDERD_GID@

sysconf_sysconfigdir = ${sysconfdir}/sysconfig
sysconf_sysconfig_namsdir = ${sysconf_sysconfigdir}/nams

sysconf_namsdir = ${sysconfdir}/nams
sysconf_nams_defenderddir = ${sysconf_namsdir}/defenderd
sysconf_nams_defenderd_xml_cfg_ddir = ${sysconf_nams_defenderddir}/xml.cfg.d

localstate_rundir = ${localstatedir}/run
localstate_run_namsdir = ${localstate_rundir}/nams
localstate_run_nams_defenderddir = ${localstate_run_namsdir}/defenderd

localstate_logdir = ${localstatedir}/log
localstate_log_namsdir = ${localstate_logdir}/nams
localstate_log_nams_defenderddir = ${localstate_log_namsdir}/defenderd

localstate_libdir = ${localstatedir}/lib
localstate_lib_namsdir = ${localstate_libdir}/nams
localstate_lib_nams_defenderddir = ${localstate_lib_namsdir}/defenderd

SYSCONF_NAMS_DIR = ${sysconf_namsdir}

NAMS_DEFENDERD_LOCALSTATE_RUN_DIR = ${localstate_run_nams_defenderddir}
NAMS_DEFENDERD_LOCALSTATE_LOG_DIR = ${localstate_log_nams_defenderddir}

DEFENDERD_PROG_NAME = defenderd
DEFENDERD_APP = ${bindir}/${DEFENDERD_PROG_NAME}
DEFENDERD_CFG_FILE = ${sysconf_nams_defenderd_xml_cfg_ddir}/defenderd.xml.cfg
DEFENDERD_PID_FILE = ${localstate_run_nams_defenderddir}/defenderd.pid
DEFENDERD_EXTRA_OPTIONS_FILE = ${sysconf_sysconfigdir}/defenderd

LOCALSTATE_RUN_NAMS_DEFENDERD_DIR = ${localstate_run_nams_defenderddir}
LOCALSTATE_LOG_NAMS_DEFENDERD_DIR = ${localstate_log_nams_defenderddir}
LOCALSTATE_LIB_NAMS_DEFENDERD_DIR = ${localstate_lib_nams_defenderddir}

sysconf_rc_ddir = ${sysconfdir}/rc.d
sysconf_rc_d_init_ddir = ${sysconf_rc_ddir}/init.d

nodist_sysconf_rc_d_init_d_SCRIPTS = \
	rc.d/init.d/defenderd

nodist_sysconf_nams_defenderd_xml_cfg_d_DATA = \
	nams/defenderd/xml.cfg.d/defenderd.xml.cfg

dist_noinst_SCRIPTS = \
	rc.d/init.d/defenderd.in

dist_noinst_DATA = \
	nams/defenderd/xml.cfg.d/defenderd.xml.cfg.in

dist_sysconf_sysconfig_nams_SCRIPTS = \
	sysconfig/nams/defenderd

nams/defenderd/xml.cfg.d/defenderd.xml.cfg: nams/defenderd/xml.cfg.d/defenderd.xml.cfg.in Makefile
	$(MKDIR_P) nams/defenderd/xml.cfg.d
	$(SED) \
		-e "s|[@]DEFENDERD_PROG_NAME@|${DEFENDERD_PROG_NAME}|g" \
		-e "s|[@]DEFENDERD_LOG_DIR@|${LOCALSTATE_LOG_NAMS_DEFENDERD_DIR}|g" \
		-e "s|[@]DEFENDERD_LIB_DIR@|${LOCALSTATE_LIB_NAMS_DEFENDERD_DIR}|g" \
		-e "s|[@]DEFENDERD_RUN_DIR@|${LOCALSTATE_RUN_NAMS_DEFENDERD_DIR}|g" \
			< "$<" > "$@"

rc.d/init.d/defenderd: rc.d/init.d/defenderd.in Makefile
	$(MKDIR_P) rc.d/init.d
	$(SED) \
		-e "s|[@]SYSCONFDIR@|${SYSCONFDIR}|g" \
		-e "s|[@]DEFENDERD_PROG_NAME@|${DEFENDERD_PROG_NAME}|g" \
		-e "s|[@]DEFENDERD_APP@|${DEFENDERD_APP}|g" \
		-e "s|[@]DEFENDERD_CFG@|${DEFENDERD_CFG_FILE}|g" \
		-e "s|[@]DEFENDERD_PID@|${DEFENDERD_PID_FILE}|g" \
		-e "s|[@]DEFENDERD_USER_ACCOUNT@|${DEFENDERD_USER_ACCOUNT}|g" \
		-e "s|[@]SYSCONFDIR@|${SYSCONFDIR}|g" \
		-e "s|[@]LOCALSTATEDIR@|${LOCALSTATEDIR}|g" \
		-e "s|[@]DEFENDERD_PROG_NAME@|${DEFENDERD_PROG_NAME}|g" \
		-e "s|[@]DEFENDERD_EXTRA_OPTIONS_FILE@|${DEFENDERD_EXTRA_OPTIONS_FILE}|g" \
		< "$<" > "$@"
			chmod a+x "$@"

clean-local:
	${RM} rc.d/init.d/defenderd
	${RM} nams/defenderd/xml.cfg.d/defenderd.xml.cfg
