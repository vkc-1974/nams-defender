// File		:ForkedLog.cpp
// Author	:Victor Kovalevich
// Created	:Wed Nov  4 18:06:56 +03 2020
#include "Defender/Common/ForkedLog.h"
#include <time.h>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Common::Impl;

namespace {
class EmptyTimestampRepresentationUnit: public ITimestampRepresentationUnit {
public:
    virtual std::string operator()(const struct timespec& timestamp) override {
        return std::string();
    }
};

using EmptyTimestampRepresentationUnitSPtr_t = std::shared_ptr<EmptyTimestampRepresentationUnit>;

class HumanReadableLocalTimeTimestampRepresentationUnit: public ITimestampRepresentationUnit {
public:
    virtual std::string operator()(const struct timespec& timestamp) override {
        struct tm t;
        char buff[1024];

        localtime_r(&timestamp.tv_sec, &t);

        snprintf(buff,
                 sizeof(buff),
                 "%4.4u-%2.2u-%2.2u %2.2u:%2.2u:%2.2u.%9.9lu",
                 t.tm_year + 1900,
                 t.tm_mon + 1,
                 t.tm_mday,
                 t.tm_hour,
                 t.tm_min,
                 t.tm_sec,
                 timestamp.tv_nsec);

        return std::string(buff);
    }
};

using HumanReadableLocalTimeTimestampRepresentationUnitSPtr_t = std::shared_ptr<HumanReadableLocalTimeTimestampRepresentationUnit>;

class HumanReadableUTCTimestampRepresentationUnit: public ITimestampRepresentationUnit {
public:
    virtual std::string operator()(const struct timespec& timestamp) override {
        struct tm t;
        char buff[1024];
        gmtime_r(&timestamp.tv_sec, &t);
        snprintf(buff,
                 sizeof(buff),
                 "%4.4u-%2.2u-%2.2u %2.2u:%2.2u:%2.2u.%9.9lu",
                 t.tm_year + 1900,
                 t.tm_mon + 1,
                 t.tm_mday,
                 t.tm_hour,
                 t.tm_min,
                 t.tm_sec,
                 timestamp.tv_nsec);
        return std::string(buff);
    }
};

using HumanReadableUTCTimestampRepresentationUnitSPtr_t = std::shared_ptr<HumanReadableUTCTimestampRepresentationUnit>;

class ClockTimestampRepresentationUnit: public ITimestampRepresentationUnit {
public:
    virtual std::string operator()(const struct timespec& timestamp) override {
        char buff[1024];
        snprintf(buff,
                 sizeof(buff),
                 "%lu.%9.9lu",
                 timestamp.tv_sec,
                 timestamp.tv_nsec);
        return std::string(buff);
    }
};

using ClockTimestampRepresentationUnitSPtr_t = std::shared_ptr<ClockTimestampRepresentationUnit>;

}  // namespace

namespace Defender {
namespace Common {
LogOptions::LogOptions()
    : options_(DefaultOptions) {
}

template <> void LogOptions::set<LogOptions::OptionEnum::OptionSkippedTimestamp>() {
    options_ &= ~(toIntegral(OptionFlags::LocalTimeFlag) |
                  toIntegral(OptionFlags::ClockTimeFlag) |
                  toIntegral(OptionFlags::HRTimeFlag));
}

template <> void LogOptions::set<LogOptions::OptionEnum::OptionHumanReadableTimestamp>() {
    options_ |= toIntegral(OptionFlags::HRTimeFlag);
    options_ &= ~toIntegral(OptionFlags::ClockTimeFlag);
}

template <> void LogOptions::set<LogOptions::OptionEnum::OptionClockTimestamp>() {
    options_ &= ~toIntegral(OptionFlags::HRTimeFlag);
    options_ |= toIntegral(OptionFlags::ClockTimeFlag);
}

template <> void LogOptions::set<LogOptions::OptionEnum::OptionFileTruncate>() {
    options_ |= toIntegral(OptionFlags::TruncateFileFlag);
}

template <> void LogOptions::set<LogOptions::OptionEnum::OptionFileAppend>() {
    options_ &= ~toIntegral(OptionFlags::TruncateFileFlag);
}

template <> void LogOptions::set<LogOptions::OptionEnum::OptionLocalTime>() {
    options_ |= toIntegral(OptionFlags::LocalTimeFlag);
}

template <> void LogOptions::set<LogOptions::OptionEnum::OptionUTCTime>() {
    options_ &= ~toIntegral(OptionFlags::LocalTimeFlag);
}

template <> void LogOptions::set<LogOptions::OptionEnum::OptionProdMode>() {
    options_ |= toIntegral(OptionFlags::ProdModeFlag);
}

template <> void LogOptions::set<LogOptions::OptionEnum::OptionFile>() {
    options_ |= toIntegral(OptionFlags::FileDestinationFlag);
    options_ &= ~toIntegral(OptionFlags::StreamDestinationFlag);
}

template <> void LogOptions::set<LogOptions::OptionEnum::OptionStream>() {
    options_ |= toIntegral(OptionFlags::StreamDestinationFlag);
    options_ &= ~toIntegral(OptionFlags::FileDestinationFlag);
}

template <> void LogOptions::set<LogOptions::OptionEnum::OptionThreadID>() {
    options_ |= toIntegral(OptionFlags::ThreadIDFlag);
}

template <> bool LogOptions::get<LogOptions::OptionEnum::OptionHumanReadableTimestamp>() const {
    return (options_ & toIntegral(OptionFlags::HRTimeFlag));
}

template <> bool LogOptions::get<LogOptions::OptionEnum::OptionClockTimestamp>() const {
    return (options_ & toIntegral(OptionFlags::ClockTimeFlag));
}

template <> bool LogOptions::get<LogOptions::OptionEnum::OptionSkippedTimestamp>() const {
    return (!get<LogOptions::OptionEnum::OptionHumanReadableTimestamp>() &&
            !get<LogOptions::OptionEnum::OptionClockTimestamp>());
}

template <> bool LogOptions::get<LogOptions::OptionEnum::OptionFileTruncate>() const {
    return (options_ & toIntegral(OptionFlags::TruncateFileFlag));
}

template <> bool LogOptions::get<LogOptions::OptionEnum::OptionFileAppend>() const {
    return !get<LogOptions::OptionEnum::OptionFileTruncate>();
}

template <> bool LogOptions::get<LogOptions::OptionEnum::OptionLocalTime>() const {
    return (options_ & toIntegral(OptionFlags::LocalTimeFlag));
}

template <> bool LogOptions::get<LogOptions::OptionEnum::OptionUTCTime>() const {
    return !get<LogOptions::OptionEnum::OptionLocalTime>();
}

template <> bool LogOptions::get<LogOptions::OptionEnum::OptionProdMode>() const {
    return (options_ & toIntegral(OptionFlags::ProdModeFlag));
}

template <> bool LogOptions::get<LogOptions::OptionEnum::OptionFile>() const {
    return (options_ & toIntegral(OptionFlags::FileDestinationFlag));
}

template <> bool LogOptions::get<LogOptions::OptionEnum::OptionStream>() const {
    return (options_ & toIntegral(OptionFlags::StreamDestinationFlag));
}

template <> bool LogOptions::get<LogOptions::OptionEnum::OptionThreadID>() const {
    return (options_ & toIntegral(OptionFlags::ThreadIDFlag));
}

LogTraits::LogTraits()
    : logPriority_(LogPriority::Emerg) {
}

LogTraits::LogTraits(const std::string logSource,
                     const LogPriority logPriority /*= LogPriority::Emerg*/,
                     const LogOptions& options /*= LogOptions()*/)
    : logSource_(logSource),
      logPriority_(logPriority),
      options_(options) {
}

const CPUSet_t ForkedLogTraits::DefaultCPUSet = CPUSet_t();

ForkedLogTraits::ForkedLogTraits()
    : flushPeriod_(ForkedLogTraits::DefaulFlushPeriod),
      stopSignal_(ForkedLogTraits::DefaultStopSignal),
      messageLength_(ForkedLogTraits::DefaultMessageLength),
      messageQueueSize_(ForkedLogTraits::DefaultMessageQueueSize),
      fieldDelimiterSymbol_(ForkedLogTraits::DefaultFieldDelimiterSymbol),
      maxAttemptNumber_(ForkedLogTraits::DefaultMaxAttemptNumber),
      cpuAffinityPolicy_(ForkedLogTraits::DefaultCPUAffinityPolicy),
      cpuSet_(ForkedLogTraits::DefaultCPUSet),
      idlePeriod_(ForkedLogTraits::DefaultIdlePeriod) {
}

ForkedLogTraits::ForkedLogTraits(const std::string& hostName,
                                 const std::string& sharedMemorySegmentName)
    : hostName_(hostName),
      sharedMemorySegmentName_(sharedMemorySegmentName),
      flushPeriod_(ForkedLogTraits::DefaulFlushPeriod),
      stopSignal_(ForkedLogTraits::DefaultStopSignal),
      messageLength_(ForkedLogTraits::DefaultMessageLength),
      messageQueueSize_(ForkedLogTraits::DefaultMessageQueueSize),
      fieldDelimiterSymbol_(ForkedLogTraits::DefaultFieldDelimiterSymbol),
      maxAttemptNumber_(ForkedLogTraits::DefaultMaxAttemptNumber),
      cpuAffinityPolicy_(ForkedLogTraits::DefaultCPUAffinityPolicy),
      cpuSet_(ForkedLogTraits::DefaultCPUSet),
      idlePeriod_(ForkedLogTraits::DefaultIdlePeriod) {
}

ITimestampRepresentationUnitSPtr_t buildTimestampRepresentationUnit(const LogOptions& options) {
    if (options.get<LogOptions::OptionEnum::OptionHumanReadableTimestamp>()) {
        if (options.get<LogOptions::OptionEnum::OptionLocalTime>()) {
            return std::make_shared<HumanReadableLocalTimeTimestampRepresentationUnit>();
        } else if (options.get<LogOptions::OptionEnum::OptionUTCTime>()) {
            return std::make_shared<HumanReadableUTCTimestampRepresentationUnit>();
        }
    } else if (options.get<LogOptions::OptionEnum::OptionClockTimestamp>()) {
        return std::make_shared<ClockTimestampRepresentationUnit>();
    }

    return std::make_shared<EmptyTimestampRepresentationUnit>();
}

void cleanForkedLoggerEnv(const ForkedLogTraits& forkedLogTraits) {
    if (!forkedLogTraits.sharedMemorySegmentName_.empty()) {
        boost::interprocess::shared_memory_object::remove(forkedLogTraits.sharedMemorySegmentName_.c_str());
    }
}

IForkedLoggerWrapperSPtr_t buildForkedLoggerWrapper(const std::string& destination,
                                                    const Defender::Common::LogTraits& logTraits,
                                                    const Defender::Common::ForkedLogTraits& forkedLogTraits) {
    const size_t& messageLength = forkedLogTraits.messageLength_;

#ifdef BUILD_WRAPPER
#undef BUILD_WRAPPER
#endif  // !BUILD_WRAPPER

#ifdef BUILD_WRAPPER_FINAL
#undef BUILD_WRAPPER_FINAL
#endif  // !BUILD_WRAPPER_FINAL

#define BUILD_WRAPPER(MSG_LEN)                                                                                 \
    if (messageLength <= (MSG_LEN)) {                                                                          \
        return Defender::Common::Impl::buildForkedLoggerWrapper<MSG_LEN>(Defender::Common::Impl::CreateOnly(), \
                                                                         destination,                          \
                                                                         logTraits,                            \
                                                                         forkedLogTraits);                     \
    }

#define BUILD_WRAPPER_FINAL(MSG_LEN)                                                                       \
    return Defender::Common::Impl::buildForkedLoggerWrapper<MSG_LEN>(Defender::Common::Impl::CreateOnly(), \
                                                                     destination,                          \
                                                                     logTraits,                            \
                                                                     forkedLogTraits)
    BUILD_WRAPPER(128);
    BUILD_WRAPPER(256);
    BUILD_WRAPPER(512);
    BUILD_WRAPPER(1024);
    BUILD_WRAPPER(2048);
    BUILD_WRAPPER_FINAL(4096);
    BUILD_WRAPPER_FINAL(8198);

#undef BUILD_WRAPPER
#undef BUILD_WRAPPER_FINAL
}

GlobalForkedLoggerManager GlobalForkedLoggerManager::Manager;

}  // namespace Common
}  // namespace Defender
