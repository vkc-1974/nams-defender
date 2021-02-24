noinst_PROGRAMS = \
	unit-test-1 \
	unit-test-2 \
	unit-test-3 \
	unit-test-4 \
	unit-test-5 \
	unit-test-6 \
	unit-test-7 \
	unit-test-8 \
	unit-test-9 \
	unit-test-10 \
	unit-test-11 \
	unit-test-12

dist_noinst_DATA = \
	data/ut-8-test-1.xml.cfg \
	data/ut-8-test-2.xml.cfg \
	data/ut-8-test-3.xml.cfg \
	data/ut-8-test-4.xml.cfg \
	data/ut-9-test-1.xml.cfg \
	data/ut-10-test-1.xml.cfg \
	data/ut-10-test-2.xml.cfg \
	cfg/defenderd.test.stdout.xml \
	cfg/defenderd.test.file.xml

dist_noinst_SCRIPTS = \
	scripts/test-sip-client.py \
	scripts/test_sip_client/__init__.py \
	scripts/test_sip_client/help.py \
	scripts/run.tcp.sh \
	scripts/run.udp.sh

TEST_DATA_DIR = \
	$(abspath $(srcdir)/data)

LDFLAGS_COMMON = \
	../src/libdefender.la \
	@BOOST_LDFLAGS@ \
	@BOOST_ASIO_LIB@ \
	@BOOST_PROGRAM_OPTIONS_LIB@ \
	@BOOST_FILESYSTEM_LIB@ \
	@BOOST_UNIT_TEST_FRAMEWORK_LIB@ \
	-lpthread \
	@RT_LDFLAG@

CXXFLAGS_COMMON = \
	-Wno-deprecated-declarations \
	-I${top_srcdir}/include \
	-I../include \
	@BOOST_CPPFLAGS@ \
	"-DTEST_DATA_DIR=\"$(TEST_DATA_DIR)\""

DEPENDENCIES_COMMON = \
	../src/libdefender.la \
	Makefile

unit_test_1_SOURCES = \
	UnitTest-1.cpp

unit_test_1_CXXFLAGS = \
	${CXXFLAGS_COMMON}

unit_test_1_LDFLAGS = \
	${LDFLAGS_COMMON}

unit_test_1_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

unit_test_2_SOURCES = \
	UnitTest-2.cpp

unit_test_2_CXXFLAGS = \
	${CXXFLAGS_COMMON}

unit_test_2_LDFLAGS = \
	${LDFLAGS_COMMON}

unit_test_2_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

unit_test_3_SOURCES = \
	UnitTest-3.cpp

unit_test_3_CXXFLAGS = \
	${CXXFLAGS_COMMON}

unit_test_3_LDFLAGS = \
	${LDFLAGS_COMMON}

unit_test_3_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

unit_test_4_SOURCES = \
	UnitTest-4.cpp

unit_test_4_CXXFLAGS = \
	${CXXFLAGS_COMMON}

unit_test_4_LDFLAGS = \
	${LDFLAGS_COMMON}

unit_test_4_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

unit_test_5_SOURCES = \
	UnitTest-5.cpp

unit_test_5_CXXFLAGS = \
	${CXXFLAGS_COMMON}

unit_test_5_LDFLAGS = \
	${LDFLAGS_COMMON}

unit_test_5_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

unit_test_6_SOURCES = \
	UnitTest-6.cpp

unit_test_6_CXXFLAGS = \
	${CXXFLAGS_COMMON}

unit_test_6_LDFLAGS = \
	${LDFLAGS_COMMON}

unit_test_6_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

unit_test_7_SOURCES = \
	UnitTest-7.cpp

unit_test_7_CXXFLAGS = \
	${CXXFLAGS_COMMON}

unit_test_7_LDFLAGS = \
	${LDFLAGS_COMMON}

unit_test_7_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

unit_test_8_SOURCES = \
	UnitTest-8.cpp

unit_test_8_CXXFLAGS = \
	${CXXFLAGS_COMMON}

unit_test_8_LDFLAGS = \
	${LDFLAGS_COMMON}

unit_test_8_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

unit_test_9_SOURCES = \
	UnitTest-9.cpp

unit_test_9_CXXFLAGS = \
	${CXXFLAGS_COMMON}

unit_test_9_LDFLAGS = \
	${LDFLAGS_COMMON}

unit_test_9_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

unit_test_10_SOURCES = \
	UnitTest-10.cpp

unit_test_10_CXXFLAGS = \
	${CXXFLAGS_COMMON}

unit_test_10_LDFLAGS = \
	${LDFLAGS_COMMON}

unit_test_10_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

unit_test_11_SOURCES = \
	UnitTest-11.cpp

unit_test_11_CXXFLAGS = \
	${CXXFLAGS_COMMON}

unit_test_11_LDFLAGS = \
	${LDFLAGS_COMMON}

unit_test_11_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

unit_test_12_SOURCES = \
	UnitTest-12.cpp

unit_test_12_CXXFLAGS = \
	${CXXFLAGS_COMMON}

unit_test_12_LDFLAGS = \
	${LDFLAGS_COMMON}

unit_test_12_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

.INTERMEDIATE: test-1 test-2 test-3 test-4 test-5 test-6 test-7 test-8 test-9 test-10 test-11

check: test-1 test-2 test-3 test-4 test-5 test-6 test-7 test-8 test-9 test-10 test-11 test-12

test-%: ./unit-test-% Makefile
	./unit-$@ --show_progress=yes --log_level=all
