ACLOCAL_AMFLAGS = "-Im4"
SUBDIRS = systemd etc tmpfiles.d include src test bench

dist_doc_DATA = \
	ChangeLog \
	COPYING \
	README.md \
	INSTALL.md \
	AUTHORS \
	NEWS

dist_noinst_DATA = \
	NAMSDefender.spec \
	m4/ax_library_versioning.m4

@DX_RULES@

install-data-local: doxygen-doc
	mkdir -p ${DESTDIR}${docdir}
	cp -r docs/* ${DESTDIR}${docdir}

uninstall-local:
	${RM} -r ${DESTDIR}${docdir}/*

README: README.md
	cp ${top_srcdir}/README.md README

INSTALL: INSTALL.md
	cp ${top_srcdir}/INSTALL.md INSTALL

clean-local:
	${RM} ${DX_CLEANFILES}
	${RM} README
	${RM} INSTALL
