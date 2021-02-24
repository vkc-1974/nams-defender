// File		:BenchTest-2pub.cpp
// Author	:Victor Kovalevich
// Created	:Tue Feb 23 13:28:21 2021
#include "Defender/Common/ForkedLog.h"
#include <boost/program_options.hpp>
#include <boost/exception/diagnostic_information.hpp>
#include <chrono>
#include <algorithm>
#include <iostream>
#include <boost/filesystem.hpp>

using namespace Defender;
using namespace Defender::Common;

namespace {
const std::size_t Iterations = 10;
const std::size_t Threads = 1;
const std::size_t QueueSize = 8 * 1024;

const std::string sharedMemorySegmentNamePrefix = "bench-test-shared-memory-segment-";
const std::string sharedMemorySegmentName = sharedMemorySegmentNamePrefix + boost::lexical_cast<std::string>(getpid());
const std::string logSource = "bench-test-2";
const std::string logFileName = "/tmp/forked-logger-bench-test.2.log";

const int StopSignal = SIGTERM;
const std::string hostname = "localhost";

using FileLogger_t = Defender::Common::ForkedFileLogger<1024>;
using FileLoggerPtr_t = FileLogger_t*;
using FileLoggerUPtr_t = std::unique_ptr<FileLogger_t>;

using Duration_t = std::chrono::high_resolution_clock::duration;
using DurationVector_t = std::vector<Duration_t>;
using ResultDurationVector_t = std::vector<DurationVector_t>;
using ThreadVector_t = std::vector<std::thread>;

class CleanUpShMemSegment {
public:
    inline CleanUpShMemSegment(const std::string& s)
        : s_(s) {
        fprintf(stderr,
                "%s[%d]: remove(%s)\n",
                __FUNCTION__,
                getpid(),
                s_.c_str());
        boost::interprocess::shared_memory_object::remove(s_.c_str());
    }

    inline ~CleanUpShMemSegment() {
        fprintf(stderr,
                "%s[%d]: remove(%s)\n",
                __FUNCTION__,
                getpid(),
                s_.c_str());
        boost::interprocess::shared_memory_object::remove(s_.c_str());
    }

private:
    std::string s_;
};

using CleanUpShMemSegmentUPtr_t = std::unique_ptr<CleanUpShMemSegment>;

//
// Number of FORKED_LOG_xxx operations invioked in the test
const std::size_t magicNumber = 9;

void doIteration(Defender::Common::IForkedLoggerWrapper* pLogger,
                 const std::size_t msgNum,
                 const pid_t pid,
                 const tid_t tid) {
    FORKED_LOG_EMERGT(*pLogger, tid, "EMERG message [%lu] from [%d][%d]", msgNum, pid, tid);
    FORKED_LOG_FATALT(*pLogger, tid, "FATAL message [%lu] from [%d][%d]", msgNum, pid, tid);
    FORKED_LOG_ALERTT(*pLogger, tid, "ALERT message [%lu] from [%d][%d]", msgNum, pid, tid);
    FORKED_LOG_CRITT(*pLogger, tid, "CRIT message [%lu] from [%d][%d]", msgNum, pid, tid);
    FORKED_LOG_ERRORT(*pLogger, tid, "ERROR message [%lu] from [%d][%d]", msgNum, pid, tid);
    FORKED_LOG_WARNT(*pLogger, tid, "WARN message [%lu] from [%d][%d]", msgNum, pid, tid);
    FORKED_LOG_NOTICET(*pLogger, tid, "NOTICE message [%lu] from [%d][%d]", msgNum, pid, tid);
    FORKED_LOG_INFOT(*pLogger, tid, "INFO message [%lu] from [%d][%d]", msgNum, pid, tid);
    FORKED_LOG_DEBUGT(*pLogger, tid, "DEBUG message [%lu] from [%d][%d]", msgNum, pid, tid);
}

void doTests(Defender::Common::IForkedLoggerWrapper* pLogger,
             const std::size_t iNumber,
             DurationVector_t* ts) {
    pid_t pid = getpid();
    tid_t tid = getTid();
    for (size_t i = 0; i < iNumber; i++) {
        auto begin = std::chrono::high_resolution_clock::now();
        doIteration(pLogger, i, pid, tid);
        auto end = std::chrono::high_resolution_clock::now();
        (*ts)[i] = (end - begin) / magicNumber;
    }
}

}  // namespace

int main(const int argC, const char** argV) {
    namespace po = boost::program_options;
    namespace fs = boost::filesystem;
    int retCode = SUCCESS;
    po::variables_map vm;

    try {
        std::size_t iNumber = 0;
        std::size_t tNumber = 0;
        std::size_t qSize = 0;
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
             po::value<std::size_t>(&qSize)->default_value(QueueSize));

        po::store(po::parse_command_line(argC, argV, options), vm);
        po::notify(vm);
        if (vm.count("help")) {
            std::cout << options << std::endl;
            return DISPLAY_HELP;
        }

        DurationVector_t med;
        ResultDurationVector_t tts(tNumber);
        ThreadVector_t threads;

        for_each(tts.begin(),
                 tts.end(),
                 [&](ResultDurationVector_t::value_type& ts) {
                     for (std::size_t i = 0; i < iNumber; i++) {
                         ts.emplace_back(std::chrono::nanoseconds(0));
                     }
                 });

        LogOptions logOptions;
        logOptions.set<LogOptions::OptionEnum::OptionHumanReadableTimestamp>();
        logOptions.set<LogOptions::OptionEnum::OptionFileTruncate>();
        logOptions.set<LogOptions::OptionEnum::OptionLocalTime>();
        logOptions.set<LogOptions::OptionEnum::OptionFile>();
        logOptions.set<LogOptions::OptionEnum::OptionThreadID>();

        const pid_t pid = getpid();
        const tid_t tid = getTid();

        LogTraits logTraits(logSource, LogPriority::Debug, logOptions);
        ForkedLogTraits forkedLogTraits(hostname, sharedMemorySegmentName);

        forkedLogTraits.messageQueueSize_ = qSize;
        // forkedLogTraits.flushPeriod_ = boost::posix_time::seconds(1);

        cleanForkedLoggerEnv(forkedLogTraits);

        IForkedLoggerWrapperSPtr_t pLogger = buildForkedLoggerWrapper(logFileName,
                                                                      logTraits,
                                                                      forkedLogTraits);
        for (std::size_t i = 0; i < tNumber; i++) {
            DurationVector_t * pTs = &tts[i];
            Defender::Common::IForkedLoggerWrapper*  pL = pLogger.get();
            threads.push_back(std::thread([=]() {
                doTests(pL, iNumber, pTs);
            }));
        }

        while (threads.empty() == false) {
            ThreadVector_t::value_type& pT = *(threads.begin());
            pT.join();
            threads.erase(threads.begin());
        }

        Duration_t minD = *(tts.cbegin()->cbegin());
        Duration_t maxD = *(tts.cbegin()->crbegin());
        Duration_t averageD = std::chrono::nanoseconds(0);
        Duration_t medianD;

        std::for_each(tts.begin(),
                      tts.end(),
                      [&](ResultDurationVector_t::value_type& ts) {
                          std::sort(ts.begin(), ts.end());
                          if (minD > *(ts.begin())) {
                              minD = *(ts.begin());
                          }
                          if (maxD < *(ts.crbegin())) {
                              maxD = *(ts.crbegin());
                          }
                          std::for_each(ts.cbegin(),
                                        ts.cend(),
                                        [&](const DurationVector_t::value_type& d) {
                                            averageD += d;
                                        });
                          Duration_t medianD;
                          if (ts.size() % 2) {
                              medianD = ts[ts.size() / 2];
                          } else {
                              medianD = (ts[ts.size() / 2] + ts[ts.size() / 2 - 1]) / 2;
                          }
                          med.push_back(medianD);
                      });

        std::sort(med.begin(), med.end());

        if (med.size() % 2) {
            medianD = med[med.size() / 2];
        } else {
            medianD = (med[med.size() / 2] + med[med.size() / 2 - 1]) / 2;
        }

        averageD /= (tNumber * iNumber);

        const auto minVal = std::chrono::duration_cast<std::chrono::nanoseconds>(minD).count();
        const auto maxVal = std::chrono::duration_cast<std::chrono::nanoseconds>(maxD).count();
        const auto averageVal = std::chrono::duration_cast<std::chrono::nanoseconds>(averageD).count();
        const auto medianVal = std::chrono::duration_cast<std::chrono::nanoseconds>(medianD).count();
        
        std::cout << "   Threads: [" << tNumber << "]" << std::endl;
        std::cout << "Iterations: [" << iNumber << "]" << std::endl;
        std::cout << "       Min: [" << minVal << "]" << std::endl;
        std::cout << "       Max: [" << maxVal << "]" << std::endl;
        std::cout << "   Average: [" << averageVal << "]" << std::endl;
        std::cout << "    Median: [" << medianVal << "]" << std::endl;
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
