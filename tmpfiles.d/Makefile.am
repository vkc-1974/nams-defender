lib_tmpfiles_ddir = ${prefix}/lib/tmpfiles.d

LOCALSTATEDIR = ${localstatedir}
DEFENDERD_UID  = @DEFENDERD_UID@
DEFENDERD_GID  = @DEFENDERD_GID@
PERMISSIONS   = 755

localstate_logdir = ${localstatedir}/log
localstate_log_namsdir = ${localstate_logdir}/nams
localstate_log_nams_defenderddir = ${localstate_log_namsdir}/defenderd

localstate_libdir = ${localstatedir}/lib
localstate_lib_namsdir = ${localstate_libdir}/nams
localstate_lib_nams_defenderddir = ${localstate_lib_namsdir}/defenderd

localstate_rundir = ${localstatedir}/run
localstate_run_namsdir = ${localstate_rundir}/nams
localstate_run_nams_defenderddir = ${localstate_run_namsdir}/defenderd

LOCALSTATE_LOG_NAMS_DEFENDERD_DIR = ${localstate_log_nams_defenderddir}
LOCALSTATE_LIB_NAMS_DEFENDERD_DIR = ${localstate_lib_nams_defenderddir}
LOCALSTATE_RUN_NAMS_DEFENDERD_DIR = ${localstate_run_nams_defenderddir}

dist_noinst_DATA = \
	defenderd.conf.in

nodist_lib_tmpfiles_d_DATA = \
	defenderd.conf

defenderd.conf: defenderd.conf.in Makefile
	$(SED) \
		-e "s|[@]DEFENDERD_LOG_DIR@|${LOCALSTATE_LOG_NAMS_DEFENDERD_DIR}|g" \
		-e "s|[@]DEFENDERD_LIB_DIR@|${LOCALSTATE_LIB_NAMS_DEFENDERD_DIR}|g" \
		-e "s|[@]DEFENDERD_RUN_DIR@|${LOCALSTATE_RUN_NAMS_DEFENDERD_DIR}|g" \
		-e "s|[@]DEFENDERD_UID@|${DEFENDERD_UID}|g" \
		-e "s|[@]DEFENDERD_GID@|${DEFENDERD_GID}|g" \
		-e "s|[@]PERMISSIONS@|${PERMISSIONS}|g" \
			< "$<" > "$@"

clean-local:
	${RM} defenderd.conf
