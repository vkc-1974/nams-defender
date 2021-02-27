// File		:BenchTest.h
// Author	:Victor Kovalevich
// Created	:Sun Feb 28 01:34:46 2021
#pragma once
#include "Defender/Common/Utils.h"
#include <boost/filesystem.hpp>
#include <random>
#include <iostream>
#include <chrono>
#include <algorithm>
#include <inttypes.h>
#include <stdio.h>

namespace BenchTest {
using Duration_t = std::chrono::high_resolution_clock::duration;
using DurationVector_t = std::vector<Duration_t>;
using TimePoint_t = std::chrono::time_point<std::chrono::high_resolution_clock>;

struct ResultDurationData {
    TimePoint_t publishStart_;
    TimePoint_t publishFinish_;
    DurationVector_t logPublishData_;

    ResultDurationData() = default;
    ~ResultDurationData() = default;
    ResultDurationData(const ResultDurationData&) = default;
    ResultDurationData(ResultDurationData&&) = default;

    ResultDurationData(const std::size_t iNumber)
        : publishStart_(std::chrono::nanoseconds(0)),
          publishFinish_(std::chrono::nanoseconds(0)) {
        for (std::size_t i = 0; i < iNumber; i++) {
            logPublishData_.emplace_back(std::chrono::nanoseconds(0));
        }
    }
};

using ResultDurationVector_t = std::vector<ResultDurationData>;
using ThreadVector_t = std::vector<std::thread>;

void init(ResultDurationVector_t& tts,
          const std::size_t iNumber,
          const std::size_t tNumber) {
    for (std::size_t i = 0; i < tNumber; i++) {
        tts.emplace_back(iNumber);
    }
}

template <class TestFunc, class Logger>
void doTests(TestFunc doIteration,
             Logger* pLogger,
             const std::size_t magicNumber,
             const std::size_t iNumber,
             const std::size_t tNumber,
             const std::size_t qSize,
             const boost::posix_time::time_duration flushPeriod,
             ResultDurationData* ts) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<boost::int64_t> startDellayDist(flushPeriod.total_microseconds() * 1 / 4,
                                                                  flushPeriod.total_microseconds() * 3 / 4);
    std::uniform_int_distribution<boost::int64_t> publishDelayDist(flushPeriod.total_microseconds() * 1 / 10000,
                                                                   flushPeriod.total_microseconds() * 2 / 10000);
    const pid_t pid = getpid();
    const Defender::Common::tid_t tid = Defender::Common::getTid();
    const std::size_t publishThreshold = (tNumber > 1) ? (qSize / tNumber) : (qSize * 55 / 100);
    std::uniform_int_distribution<boost::int64_t> breachPublishThreshodSleepPeriodDist(flushPeriod.total_microseconds() * 1 / 5,
                                                                                       flushPeriod.total_microseconds() * 3 / 5);
    std::size_t msgCount = 0;

#if 1
    // clang-format off
    printf("[%d][%d]: flushPeriod: [%" PRId64 "] usec, "
           "startDellayDist: [%" PRId64 ":%" PRId64 "] usec, "
           "publishDelayDist: [%" PRId64 ":%" PRId64 "] usec, "
           "publishThreshold: [%lu], "
           "breachPublishThreshodSleepPeriodDist: [%" PRId64 ":%" PRId64 "] usec\n",
           pid,
           tid,
           flushPeriod.total_microseconds(),
           startDellayDist.min(), startDellayDist.max(),
           publishDelayDist.min(), publishDelayDist.max(),
           publishThreshold,
           breachPublishThreshodSleepPeriodDist.min(), breachPublishThreshodSleepPeriodDist.max());
    // clang-format on
#endif  // 0/1

    std::this_thread::sleep_for(std::chrono::microseconds(startDellayDist(gen)));
    ts->publishStart_ = std::chrono::high_resolution_clock::now();

    bool sleepBreachPublishThreshod = true;
    bool sleePublishDelay = true;

    if (breachPublishThreshodSleepPeriodDist.min() == breachPublishThreshodSleepPeriodDist.max() &&
        breachPublishThreshodSleepPeriodDist.min() == 0 &&
        breachPublishThreshodSleepPeriodDist.max() == 0) {
        sleepBreachPublishThreshod = false;
    }

    if (publishDelayDist.min() == publishDelayDist.max() &&
        publishDelayDist.min() == 0 &&
        publishDelayDist.max() == 0) {
        sleePublishDelay = false;
    }

#if 0
    // clang-format off
    printf("[%d][%d]: "
           "publishStart: [%" PRId64 "]\n",
           pid, tid,
           ts->publishStart_.time_since_epoch().count());
    // clang-format on
#endif  // 0/1

    for (size_t i = 0; i < iNumber; i++) {
        auto begin = std::chrono::high_resolution_clock::now();
        const std::size_t itMsgNum = doIteration(pLogger, i, pid, tid);
        auto end = std::chrono::high_resolution_clock::now();
        ts->logPublishData_[i] = (end - begin) / itMsgNum;
        if (sleepBreachPublishThreshod && (msgCount += itMsgNum) >= publishThreshold) {
#if 0
            // clang-format off
            printf("[%d][%d]: "
                   "breached publishThreshold: [%lu][%lu][%lu], "
                   "breachPublishThreshodSleepPeriodDist: [%" PRId64 ":%" PRId64 "] usec\n",
                   pid, tid,
                   publishThreshold, msgCount, (i + 1) * itMsgNum,
                   breachPublishThreshodSleepPeriodDist.min(), breachPublishThreshodSleepPeriodDist.max());
            // clang-format on
#endif  // 0
            msgCount = 0;
            std::this_thread::sleep_for(std::chrono::microseconds(breachPublishThreshodSleepPeriodDist(gen)));
            continue;
        }
        if (sleePublishDelay && tNumber > 1) {
            std::this_thread::sleep_for(std::chrono::microseconds(publishDelayDist(gen)));
        }
    }

    ts->publishFinish_ = std::chrono::high_resolution_clock::now();

#if 1
    const auto tD = std::chrono::duration_cast<std::chrono::nanoseconds>(ts->publishFinish_ - ts->publishStart_);
    const double s = double(iNumber * magicNumber) * 1000000000 / double(tD.count());
    // clang-format off
    printf("[%d][%d]: "
           "publishFinish: [%" PRId64 "], "
           "work time: [%" PRId64 "], "
           "stream: [%f]\n",
           pid, tid,
           ts->publishFinish_.time_since_epoch().count(),
           tD.count(),
           s);
    // clang-format on
#endif  // 0/1
}

void histogram(std::ostream& os,
               const std::string& h1,
               const std::string& h2,
               const ResultDurationVector_t& tts) {
    os << h1
       << "| "
       << std::setw(9) << "10%"
       << " | "
       << std::setw(9) << "20%"
       << " | "
       << std::setw(9) << "30%"
       << " | "
       << std::setw(9) << "40%"
       << " | "
       << std::setw(9) << "50%"
       << " | "
       << std::setw(9) << "60%"
       << " | "
       << std::setw(9) << "70%"
       << " | "
       << std::setw(9) << "80%"
       << " | "
       << std::setw(9) << "90%"
       << " | "
       << std::setw(9) << "100%"
       << " |"
       << std::endl;
    for (const auto& ts: tts) {
        const std::size_t i10 = ((ts.logPublishData_.size() - 1) * 10) / 100;
        const std::size_t i20 = ((ts.logPublishData_.size() - 1) * 20) / 100;
        const std::size_t i30 = ((ts.logPublishData_.size() - 1) * 30) / 100;
        const std::size_t i40 = ((ts.logPublishData_.size() - 1) * 40) / 100;
        const std::size_t i50 = ((ts.logPublishData_.size() - 1) * 50) / 100;
        const std::size_t i60 = ((ts.logPublishData_.size() - 1) * 60) / 100;
        const std::size_t i70 = ((ts.logPublishData_.size() - 1) * 70) / 100;
        const std::size_t i80 = ((ts.logPublishData_.size() - 1) * 80) / 100;
        const std::size_t i90 = ((ts.logPublishData_.size() - 1) * 90) / 100;
        const std::size_t i100 = ((ts.logPublishData_.size() - 1) * 100) / 100;
        os << h2
           << "| "
           << std::setw(9) << ts.logPublishData_.at(i10).count() << " | "
           << std::setw(9) << ts.logPublishData_.at(i20).count() << " | "
           << std::setw(9) << ts.logPublishData_.at(i30).count() << " | "
           << std::setw(9) << ts.logPublishData_.at(i40).count() << " | "
           << std::setw(9) << ts.logPublishData_.at(i50).count() << " | "
           << std::setw(9) << ts.logPublishData_.at(i60).count() << " | "
           << std::setw(9) << ts.logPublishData_.at(i70).count() << " | "
           << std::setw(9) << ts.logPublishData_.at(i80).count() << " | "
           << std::setw(9) << ts.logPublishData_.at(i90).count() << " | "
           << std::setw(9) << ts.logPublishData_.at(i100).count() << " |"
           << std::endl;
    }
}

void processStatistics(ResultDurationVector_t& tts,
                       const std::size_t magicNumber,
                       const std::size_t iNumber,
                       const std::size_t tNumber,
                       const std::size_t qSize,
                       const boost::filesystem::path& logFile) {
    Duration_t minD = *(tts.cbegin()->logPublishData_.cbegin());
    Duration_t maxD = *(tts.cbegin()->logPublishData_.crbegin());
    Duration_t averageD = std::chrono::nanoseconds(0);
    DurationVector_t med;
    Duration_t medianD;
    TimePoint_t publishStart = tts.cbegin()->publishStart_;
    TimePoint_t publishFinish = tts.cbegin()->publishFinish_;

    std::for_each(tts.begin(),
                  tts.end(),
                  [&](ResultDurationVector_t::value_type& ts) {
                      const auto t = std::chrono::duration_cast<std::chrono::nanoseconds>(ts.publishFinish_ - ts.publishStart_).count() / 1000000000;
                      auto& logPublishData = ts.logPublishData_;
                      if (publishStart > ts.publishStart_) {
                          publishStart = ts.publishStart_;
                      }
                      if (publishFinish < ts.publishFinish_) {
                          publishFinish = ts.publishFinish_;
                      }
                      std::sort(logPublishData.begin(), logPublishData.end());
                      if (minD > *(logPublishData.cbegin())) {
                          minD = *(logPublishData.cbegin());
                      }
                      if (maxD < *(logPublishData.crbegin())) {
                          maxD = *(logPublishData.crbegin());
                      }
                      std::for_each(logPublishData.cbegin(),
                                    logPublishData.cend(),
                                    [&](const DurationVector_t::value_type& d) {
                                        averageD += d;
                                    });
                      Duration_t medianD;
                      if (logPublishData.size() % 2) {
                          medianD = logPublishData[logPublishData.size() / 2];
                      } else {
                          medianD = (logPublishData[logPublishData.size() / 2] + logPublishData[logPublishData.size() / 2 - 1]) / 2;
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
    const auto msgNumber = tNumber * iNumber * magicNumber;
    const auto workTime = double(std::chrono::duration_cast<std::chrono::nanoseconds>(publishFinish - publishStart).count()) / 1000000000;
    const auto postStream = double(msgNumber) / workTime;

    std::cout << "    Threads: [" << tNumber << "]" << std::endl;
    std::cout << "      Queue: [" << qSize << "]" << std::endl;
    std::cout << " Iterations: [" << iNumber << "]" << std::endl;
    std::cout << "Posted msgs: [" << msgNumber << "]" << std::endl;
    std::cout << "  Work time: [" << std::fixed << std::setprecision(9) << workTime << "]" << std::endl;
    std::cout << "Post stream: [" << std::fixed << std::setprecision(9) << postStream << "]" << std::endl;
    std::cout << "        Min: [" << minVal << "]" << std::endl;
    std::cout << "        Max: [" << maxVal << "]" << std::endl;
    std::cout << "    Average: [" << averageVal << "]" << std::endl;
    std::cout << "     Median: [" << medianVal << "]" << std::endl;
    std::cout << "   Log file: [" << logFile << "]" << std::endl;
    histogram(std::cout, "  Histogram: ", "             ", tts);
    std::cout << "$$$ "
              << tNumber << " "
              << qSize << " "
              << iNumber << " "
              << msgNumber << " "
              << std::fixed << std::setprecision(9) << workTime << " "
              << std::fixed << std::setprecision(9) << postStream << " "
              << minVal << " "
              << maxVal << " "
              << averageVal << " "
              << medianVal << " "
              << logFile
              << std::endl;
}

}  // namespace BenchTest
