// File		:BenchTest-spdlog.cpp
// Author	:Victor Kovalevich
// Created	:Tue Feb 23 13:28:21 2021
#include <boost/program_options.hpp>
#include <boost/exception/diagnostic_information.hpp>
#include <spdlog/spdlog.h>
#include <spdlog/async.h>
#include <spdlog/sinks/basic_file_sink.h>
#include "BenchTest.h"

using namespace Defender;
using namespace Defender::Common;
using namespace BenchTest;

namespace {
const std::size_t Iterations = 10;
const std::size_t Threads = 1;
const std::size_t QueueSize = 8 * 1024;
const boost::filesystem::path DestinationDir(".");

const std::string logSource = "bench-test-spdlog";
const std::string logFileName = "spdlog-bench-test.log";

const std::string hostname = "localhost";

//
// Number of log operations invioked in the test
const std::size_t MagicNumber = 9 * 2;

std::size_t doIteration(spdlog::logger* pLogger,
                        const std::size_t msgNum,
                        const pid_t pid,
                        const tid_t tid) {
    std::size_t i = 2;
    do {
        pLogger->critical("Critical message [{}] from [{}][{}]", msgNum, pid, tid);
        pLogger->error("Error message [{}] from [{}][{}]", msgNum, pid, tid);
        pLogger->warn("Warn message [{}] from [{}][{}]", msgNum, pid, tid);
        pLogger->info("Info message [{}] from [{}][{}]", msgNum, pid, tid);
        pLogger->debug("Debug message [{}] from [{}][{}]", msgNum, pid, tid);
        pLogger->trace("Trace message [{}] from [{}][{}]", msgNum, pid, tid);
        pLogger->critical("Critical message [{}] from [{}][{}]", msgNum, pid, tid);
        pLogger->error("Error message [{}] from [{}][{}]", msgNum, pid, tid);
        pLogger->warn("Warn message [{}] from [{}][{}]", msgNum, pid, tid);
    } while (--i > 0);

    return MagicNumber;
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
        boost::filesystem::path dDir = "./";
        po::options_description options("SpdLog Logger test application options");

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
             po::value<boost::filesystem::path>(&dDir)->default_value(DestinationDir));

        po::store(po::parse_command_line(argC, argV, options), vm);
        po::notify(vm);
        if (vm.count("help")) {
            std::cout << options << std::endl;
            return DISPLAY_HELP;
        }

        ResultDurationVector_t tts;
        ThreadVector_t threads;

        init(tts, iNumber, tNumber);

        // auto flushPeriod = std::chrono::seconds(1);
        // auto flushPeriod = std::chrono::seconds(1) / (MagicNumber * tNumber);
        auto flushPeriod = std::chrono::microseconds(1000000) / (MagicNumber * tNumber);
            
        // spdlog::flush_every(flushPeriod);

        const auto logFile = dDir / logFileName;
        
        auto threadPool = std::make_shared<spdlog::details::thread_pool>(qSize, /*1*/ tNumber);
        auto fileSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logFile.c_str(), true);

        fileSink->set_level(spdlog::level::trace);
        auto logger = std::make_shared<spdlog::async_logger>(logSource,
                                                             std::move(fileSink),
                                                             std::move(threadPool),
                                                             spdlog::async_overflow_policy::block);
        logger->set_pattern("%Y-%m-%d %H:%M:%S.%F localhost %n %P %t %l %v");
        logger->set_level(spdlog::level::trace);

        auto pLogger = logger.get();
        const auto tD = boost::posix_time::nanoseconds(std::chrono::duration_cast<std::chrono::nanoseconds>(flushPeriod).count());
        for (std::size_t i = 0; i < tNumber; i++) {
            auto* pTs = &tts[i];
            threads.push_back(std::thread([=]() {
                doTests(doIteration,
                        pLogger,
                        MagicNumber,
                        iNumber,
                        tNumber,
                        qSize,
                        tD,
                        pTs);
            }));
        }

        while (threads.empty() == false) {
            ThreadVector_t::value_type& pT = *(threads.begin());
            pT.join();
            threads.erase(threads.begin());
        }

        processStatistics(tts, MagicNumber, iNumber, tNumber, qSize, logFile);

        spdlog::shutdown();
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
