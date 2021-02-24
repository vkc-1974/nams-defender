noinst_PROGRAMS = \
	bench-test-1 \
	bench-test-2 \
	bench-test-1pub \
	bench-test-2pub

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
	@BOOST_CPPFLAGS@

DEPENDENCIES_COMMON = \
	../src/libdefender.la \
	Makefile

bench_test_1_SOURCES = \
	BenchTest-1.cpp

bench_test_1_CXXFLAGS = \
	${CXXFLAGS_COMMON}

bench_test_1_LDFLAGS = \
	${LDFLAGS_COMMON}

bench_test_1_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

bench_test_2_SOURCES = \
	BenchTest-2.cpp

bench_test_2_CXXFLAGS = \
	${CXXFLAGS_COMMON}

bench_test_2_LDFLAGS = \
	${LDFLAGS_COMMON}

bench_test_2_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

bench_test_1pub_SOURCES = \
	BenchTest-1pub.cpp

bench_test_1pub_CXXFLAGS = \
	${CXXFLAGS_COMMON}

bench_test_1pub_LDFLAGS = \
	${LDFLAGS_COMMON}

bench_test_1pub_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

bench_test_2pub_SOURCES = \
	BenchTest-2pub.cpp

bench_test_2pub_CXXFLAGS = \
	${CXXFLAGS_COMMON}

bench_test_2pub_LDFLAGS = \
	${LDFLAGS_COMMON}

bench_test_2pub_DEPENDENCIES = \
	${DEPENDENCIES_COMMON}

.INTERMEDIATE: test-1 test-2 test-1pub test-2pub

test-%: ./bench-test-% Makefile
	./bench-$@
