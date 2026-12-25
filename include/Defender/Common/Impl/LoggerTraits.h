// File		:LoggerTraits.h
// Author	:Victor Kovalevich
// Created	:Tue Nov  3 18:18:49 2020
#pragma once
#include "Defender/Common/Types.h"
#include "Defender/Common/Utils.h"
#include <string>

namespace Defender {
namespace Common {

//!
//! @ingroup forked_logger
//!
//! @brief Supported log priorities
//!
enum class LogPriority : std::size_t {
    Debug = 0x1108,
    Info = 0x1107,
    Notice = 0x1106,
    Warn = 0x1105,
    Error = 0x1104,
    Crit = 0x1103,
    Alert = 0x1102,
    Fatal = 0x1101,
    Emerg = 0x1100
};

//!
//! @ingroup forked_logger
//!
//! @brief Logger options binary mask
//!
class LogOptions {
public:

    enum class OptionFlags: std::uint16_t {
        LocalTimeFlag         = 0x0001,
        HRTimeFlag            = 0x0002,
        ClockTimeFlag         = 0x0004,
        TruncateFileFlag      = 0x0008,
        ProdModeFlag          = 0x0010,
        FileDestinationFlag   = 0x0020,
        StreamDestinationFlag = 0x0040,
        ThreadIDFlag          = 0x0080
    };

    //!
    //! @brief Default option binary mask
    //!
    static constexpr uint64_t DefaultOptions = std::numeric_limits<std::uint64_t>::max() &
        ~(toIntegral(OptionFlags::LocalTimeFlag) |
          toIntegral(OptionFlags::HRTimeFlag) |
          toIntegral(OptionFlags::ClockTimeFlag) |
          toIntegral(OptionFlags::TruncateFileFlag) |
          toIntegral(OptionFlags::ProdModeFlag) |
          toIntegral(OptionFlags::FileDestinationFlag) |
          toIntegral(OptionFlags::ThreadIDFlag));

    //!
    //! @brief Logger options
    //!
    enum class OptionEnum {
        // clang-format off
        OptionSkippedTimestamp,       //!< Timestamp field is missing in resulting
                                      //!< log record
        OptionHumanReadableTimestamp, //!< Timestamp field in resulting log record
                                      //!< is represent in human readable format
        OptionClockTimestamp,         //!< Timestamp field in resulting log record
                                      //!< is represent in clock format
        OptionFileTruncate,           //!< Truncate resulting log file (if log is
                                      //!< redirected into a file)
        OptionFileAppend,             //!< Log records are appended to existing log
                                      //!< file (if log is redirectedinto a file)
        OptionLocalTime,              //!< Timestamp field in resulting log record
                                      //!< is represent in local time
        OptionUTCTime,                //!< Timestamp field in resulting log record
                                      //!< is represent in UTC time
        OptionProdMode,               //!< Logger is switched into PROD mode
        OptionFile,                   //!< Log records are redirected into a file
        OptionStream,                 //!< Log records are redirected into a standard
                                      //!< stream (stdout, stderr)
        OptionThreadID                //!< Use source thread Thread ID in resulting
                                      //!< log record
        // clang-format on
    };

    //!
    //! @brief Constructor
    //!
    LogOptions();

    LogOptions(const LogOptions&) = default;
    LogOptions(LogOptions&&) = default;

    //!
    //! @brief Set a logger option
    //!
    //! @tparam option option type to be processed
    //!                see @ref OptionEnum
    template <LogOptions::OptionEnum option> void set();

    //!
    //! @brief Get a logger option state
    //!
    //! @tparam option option type to be processed
    //!                see @ref OptionEnum
    template <LogOptions::OptionEnum option> bool get(void) const;

private:
    //!
    //! Option binary mask
    //!
    uint64_t options_;
};

//!
//! @ingroup forked_logger
//!
//! @brief Logger traits
//!
struct LogTraits {
    //!
    //! @brief Constructor
    //!
    //! @param[in] logSource log source, supportd values:
    //!                      * `stdout` - standard output stream
    //!                      * `stderr` - standard error stream
    //!                      * a file name - a destination file
    //!
    //! @param[in] logPriority log priority
    //! @param[in] options log options binary mask
    //!
    LogTraits(const std::string logSource,
              const LogPriority logPriority = LogPriority::Emerg,
              const LogOptions& options = LogOptions());
    LogTraits() = default;
    LogTraits(const LogTraits&) = default;
    LogTraits(LogTraits&&) = default;
    ~LogTraits() = default;
    LogTraits& operator=(const LogTraits&) = default;
    LogTraits& operator=(LogTraits&&) = default;

    //!
    //! Log source (e.g. application acronym)
    //!
    std::string logSource_ = {};

    //!
    //! Log priority
    //!
    LogPriority logPriority_ = LogPriority::Emerg;

    //!
    //! Log option binary mask
    //!
    LogOptions options_ = {};
};

using ForkedLogPolicy_t = std::function<bool (const std::size_t attempt)>;

struct ForkedLogPolicies {
    inline static const ForkedLogPolicy_t NoBlocked = [](const std::size_t) {
        return false;
    };

    inline static const ForkedLogPolicy_t Blocked = [](const std::size_t) {
        return true;
    };

    inline static ForkedLogPolicy_t BuildMaxAttemptPolicy(const std::size_t maxAttempts) {
        return [=](const std::size_t currentAttempt) {
            static const std::size_t MaxAttempts = maxAttempts;
            return (currentAttempt < maxAttempts);
        };
    }
};

//!
//! @ingroup forked_logger
//!
//! @brief Forked Logger traits
//!
struct ForkedLogTraits {
    using FlushPeriod_t = std::chrono::microseconds;

    static constexpr auto DefaulFlushPeriod = FlushPeriod_t(2000000);
    static constexpr int DefaultStopSignal = SIGUSR1;
    static constexpr std::size_t DefaultMessageLength = 128;
    static constexpr std::size_t DefaultMessageQueueSize = 4 * 1024;
    static constexpr char DefaultFieldDelimiterSymbol = ' ';
    static constexpr std::size_t DefaultMaxAttemptNumber = 1024 * 4;
    static constexpr Defender::Common::CPUAffinityPolicy DefaultCPUAffinityPolicy = CPUAffinityPolicy::InheritParentProcessPolicy;
    static constexpr std::size_t DefaultIdlePeriod = 16;
    static inline const Defender::Common::CPUSet_t DefaultCPUSet = {};

    //!
    //! @brief Constructor
    //!
    //! @param[in] hostName host name where logger is running
    //! @param[in] sharedMemorySegmentName system wide name of shared memory
    //!                                    segment used for interprocess
    //!                                    cmmunications
    //!
    ForkedLogTraits(const std::string& hostName,
                    const std::string& sharedMemorySegmentName);

    ForkedLogTraits() = default;
    ForkedLogTraits(const ForkedLogTraits&) = default;
    ForkedLogTraits(ForkedLogTraits&&) = default;
    ~ForkedLogTraits() = default;
    ForkedLogTraits& operator=(const ForkedLogTraits&) = default;
    ForkedLogTraits& operator=(ForkedLogTraits&&) = default;

    //!
    //! Host name
    //!
    std::string hostName_ = {};

    //!
    //! Shared memory segment name
    //!
    std::string sharedMemorySegmentName_ = {};

    //!
    //! Flush period (forked logger uses a periodic process to flush diagnostic
    //! messages to log destination)
    //!
    FlushPeriod_t flushPeriod_ = {};

    //!
    //! Signal used to notify Forked Logger flushing process to stop running
    //!
    int stopSignal_ = ForkedLogTraits::DefaultStopSignal;

    //!
    //! Max length of resulting log message; following values are supported:
    //! * 128
    //! * 256
    //! * 512
    //! * 1024
    //! * 2048
    //! * 4096
    //! * 8192
    //!
    std::size_t messageLength_ = ForkedLogTraits::DefaultMessageLength;

    //!
    //! MPMC queue length, must be a power of 2!
    //!
    std::size_t messageQueueSize_ = ForkedLogTraits::DefaultMessageQueueSize;

    //!
    //! Symbol used as a field delimiter in log message composer
    //!
    char fieldDelimiterSymbol_ = ForkedLogTraits::DefaultFieldDelimiterSymbol;

    //!
    //! Max number of attempts doing to push/pop a message into/from
    //! message queue
    //!
    std::size_t maxAttemptNumber_ = ForkedLogTraits::DefaultMaxAttemptNumber;

    //!
    //! CPU affinity policy applied to Forked Logger's flushing process
    //!
    Defender::Common::CPUAffinityPolicy cpuAffinityPolicy_ = ForkedLogTraits::DefaultCPUAffinityPolicy;

    //!
    //! A set of CPU units which Forked Logger's flushing process is assigned to
    //!
    Defender::Common::CPUSet_t cpuSet_ = ForkedLogTraits::DefaultCPUSet;

    //!
    //! Idle period (in cycle number) to activate force synchronization
    //!
    std::size_t idlePeriod_ = ForkedLogTraits::DefaultIdlePeriod;

    ForkedLogPolicy_t reservePolicy_ = ForkedLogPolicies::Blocked;
    ForkedLogPolicy_t pushPolicy_ = ForkedLogPolicies::Blocked;
    ForkedLogPolicy_t popPolicy_ = ForkedLogPolicies::Blocked;
};

}  // namespace Common
}  // namespace Defender
