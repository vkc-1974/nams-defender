// File		:BenchTest-2pub.cpp
// Author	:Victor Kovalevich
// Created	:Tue Feb 23 13:28:21 2021
#include "Defender/Common/ForkedLog.h"
#include "BenchTest.h"
#include <boost/program_options.hpp>
#include <boost/exception/diagnostic_information.hpp>
#include <filesystem>
#include <format>

using namespace Defender;
using namespace Defender::Common;
using namespace BenchTest;

namespace {
const std::size_t Iterations = 10;
const std::size_t Threads = 1;
const std::size_t QueueSize = 8 * 1024;
const std::filesystem::path DestinationDir(".");

const std::string sharedMemorySegmentNamePrefix = "bench-test-shared-memory-segment-";
const std::string sharedMemorySegmentName = sharedMemorySegmentNamePrefix + std::format("{}", getpid());
const std::string logSource = "bench-test-flog-2";

const std::string logFileName = "forked-logger-bench-test.2.log";

const int StopSignal = SIGTERM;
const std::string hostname = "localhost";

using FileLogger_t = Defender::Common::ForkedFileLogger<128 /*1024*/>;
using FileLoggerPtr_t = FileLogger_t*;
using FileLoggerUPtr_t = std::unique_ptr<FileLogger_t>;

//
// Number of FORKED_LOG_xxx operations invioked in the test
const std::size_t MagicNumber = 9 * 2;

std::size_t doIteration(Defender::Common::IForkedLoggerWrapper* pLogger,
                        const std::size_t msgNum,
                        const pid_t pid,
                        const tid_t tid) {
    std::size_t i = 2;
    do {
        FORKED_LOG_EMERGT(*pLogger, tid, "EMERG message [%lu] from [%d][%d]", msgNum, pid, tid);
        FORKED_LOG_FATALT(*pLogger, tid, "FATAL message [%lu] from [%d][%d]", msgNum, pid, tid);
        FORKED_LOG_ALERTT(*pLogger, tid, "ALERT message [%lu] from [%d][%d]", msgNum, pid, tid);
        FORKED_LOG_CRITT(*pLogger, tid, "CRIT message [%lu] from [%d][%d]", msgNum, pid, tid);
        FORKED_LOG_ERRORT(*pLogger, tid, "ERROR message [%lu] from [%d][%d]", msgNum, pid, tid);
        FORKED_LOG_WARNT(*pLogger, tid, "WARN message [%lu] from [%d][%d]", msgNum, pid, tid);
        FORKED_LOG_NOTICET(*pLogger, tid, "NOTICE message [%lu] from [%d][%d]", msgNum, pid, tid);
        FORKED_LOG_INFOT(*pLogger, tid, "INFO message [%lu] from [%d][%d]", msgNum, pid, tid);
        FORKED_LOG_DEBUGT(*pLogger, tid, "DEBUG message [%lu] from [%d][%d]", msgNum, pid, tid);
    } while (--i > 0);

    return MagicNumber;
}

}  // namespace

int main(const int argC, const char** argV) {
    namespace po = boost::program_options;
    namespace fs = std::filesystem;
    int retCode = SUCCESS;
    po::variables_map vm;

    try {
        std::size_t iNumber = 0;
        std::size_t tNumber = 0;
        std::size_t qSize = 0;
        std::filesystem::path dDir = "./";
        po::options_description options("Forked Logger test application options");

        // clang-format off
        options.add_options()
            ("help,h",
             "Show help")
            ("iterations,i",
             po::value<std::size_t>(&iNumber)->default_value(Iterations))
            ("threads,t",
             po::value<std::size_t>(&tNumber)->default_value(Threads))
            ("queue,q",
             po::value<std::size_t>(&qSize)->default_value(QueueSize))
            ("dir,d",
             po::value<std::filesystem::path>(&dDir)->default_value(DestinationDir));

        po::store(po::parse_command_line(argC, argV, options), vm);
        po::notify(vm);
        if (vm.count("help")) {
            std::cout << options << std::endl;
            return DISPLAY_HELP;
        }

        ResultDurationVector_t tts;
        ThreadVector_t threads;

        init(tts, iNumber, tNumber);

        LogOptions logOptions;
        logOptions.set<LogOptions::OptionEnum::OptionHumanReadableTimestamp>();
        logOptions.set<LogOptions::OptionEnum::OptionFileTruncate>();
        logOptions.set<LogOptions::OptionEnum::OptionLocalTime>();
        logOptions.set<LogOptions::OptionEnum::OptionFile>();
        logOptions.set<LogOptions::OptionEnum::OptionThreadID>();

        LogTraits logTraits(logSource, LogPriority::Debug, logOptions);
        ForkedLogTraits forkedLogTraits(hostname, sharedMemorySegmentName);

        forkedLogTraits.messageQueueSize_ = qSize;
        forkedLogTraits.maxAttemptNumber_ = 1024 * 32;
        forkedLogTraits.flushPeriod_ = ForkedLogTraits::FlushPeriod_t(2000000) / (MagicNumber * tNumber);
        ///// forkedLogTraits.flushPeriod_ = ForkedLogTraits::FlushPeriod_t(2000000);

        printf("forkedLogTraits.flushPeriod_: [%" PRId64 "] usec\n",
               forkedLogTraits.flushPeriod_.count());

        cleanForkedLoggerEnv(forkedLogTraits);
        const auto logFile = dDir / logFileName;

        IForkedLoggerWrapperSPtr_t pLogger = buildForkedLoggerWrapper(logFile.c_str(),
                                                                      logTraits,
                                                                      forkedLogTraits);
        Defender::Common::IForkedLoggerWrapper*  pL = pLogger.get();
        for (std::size_t i = 0; i < tNumber; i++) {
            ResultDurationData * pTs = &tts[i];
            threads.emplace_back([=](std::stop_token st) {
                (void)st;
                doTests(doIteration,
                        pL,
                        MagicNumber,
                        iNumber,
                        tNumber,
                        qSize,
                        forkedLogTraits.flushPeriod_,
                        pTs);
            });
        }

        while (threads.empty() == false) {
            ThreadVector_t::value_type& pT = *(threads.begin());
            pT.join();
            threads.erase(threads.begin());
        }

        processStatistics(tts, MagicNumber, iNumber, tNumber, qSize, logFile);

        pLogger.reset();

        cleanForkedLoggerEnv(forkedLogTraits);
    } catch (const std::exception& excp) {
        fprintf(stderr,
                "ERROR: STD exception due to occurred issue [%s] has been just caught, stop running\n",
                excp.what());
        retCode = NO_SUCCESS;
    } catch (const boost::exception& excp) {
        fprintf(stderr,
                "ERROR: BOOST exception due to occurred issue [%s] has been just caught, stop running\n",
                boost::diagnostic_information(excp).c_str());
        retCode = NO_SUCCESS;
    } catch (...) {
        fprintf(stderr,
                "ERROR: Unexpected unknown exception has been just caught, stop running\n");
        retCode = NO_SUCCESS;
    }

    return retCode;
}
