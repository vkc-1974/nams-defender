SYSCONFDIR = ${sysconfdir}
LOCALSTATEDIR = ${localstatedir}
BINDIR = ${bindir}
DEFENDERD_UID  = @DEFENDERD_UID@
DEFENDERD_GID  = @DEFENDERD_GID@

sysconf_sysconfigdir = ${sysconfdir}/sysconfig

sysconf_namsdir = ${sysconfdir}/nams
sysconf_nams_defenderddir = ${sysconf_namsdir}/defenderd
sysconf_nams_defenderd_xml_cfg_ddir = ${sysconf_nams_defenderddir}/xml.cfg.d

localstate_rundir = ${localstatedir}/run
localstate_run_namsdir = ${localstate_rundir}/nams
localstate_run_nams_defenderddir = ${localstate_run_namsdir}/defenderd

lib_systemd_systemdir = ${prefix}/lib/systemd/system

DEFENDERD = ${bindir}/defenderd
DEFENDERD_CFG_FILE = ${sysconf_nams_defenderd_xml_cfg_ddir}/defenderd.xml.cfg
DEFENDERD_PID_FILE = ${localstate_run_nams_defenderddir}/defenderd.pid
DEFENDERD_ENV_FILE = ${sysconf_sysconfigdir}/defenderd

dist_noinst_DATA = \
	system/defenderd.service.in

nodist_lib_systemd_system_DATA = \
	system/defenderd.service

system/defenderd.service: system/defenderd.service.in Makefile
	mkdir -p system
	$(SED) \
		-e "s|[@]DEFENDERD@|${DEFENDERD}|g" \
		-e "s|[@]DEFENDERD_ENV_FILE@|${DEFENDERD_ENV_FILE}|g" \
		-e "s|[@]DEFENDERD_CFG_FILE@|${DEFENDERD_CFG_FILE}|g" \
		-e "s|[@]DEFENDERD_PID_FILE@|${DEFENDERD_PID_FILE}|g" \
		-e "s|[@]DEFENDERD_UID@|${DEFENDERD_UID}|g" \
		-e "s|[@]DEFENDERD_GID@|${DEFENDERD_GID}|g" \
			< "$<" > "$@"

clean-local:
	${RM} system/defenderd.service
