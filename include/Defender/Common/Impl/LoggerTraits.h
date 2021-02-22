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
    //!
    //! @brief Default option binary mask
    //!
    static const uint64_t DefaultOptions;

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
    //! @brief Constructor (default)
    //!
    LogTraits();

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

    //!
    //! Log source (e.g. application acronym)
    //!
    std::string logSource_;

    //!
    //! Log priority
    //!
    LogPriority logPriority_;

    //!
    //! Log option binary mask
    //!
    LogOptions options_;
};

//!
//! @ingroup forked_logger
//!
//! @brief Forked Logger traits
//!
struct ForkedLogTraits {
    static const boost::posix_time::time_duration DefaulFlushPeriod;
    static const int DefaultStopSignal;
    static const std::size_t DefaultMessageLength;
    static const std::size_t DefaultMessageQueueSize;
    static const char DefaultFieldDelimiterSymbol;
    static const std::size_t DefaultMaxAttemptNumber;
    static const Defender::Common::CPUAffinityPolicy DefaultCPUAffinityPolicy;
    static const Defender::Common::CPUSet_t DefaultCPUSet;
    static const std::size_t DefaultIdlePeriod;

    //!
    //! @brief Constructor (default)
    //!
    ForkedLogTraits();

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

    //!
    //! Host name
    //!
    std::string hostName_;

    //!
    //! Shared memory segment name
    //!
    std::string sharedMemorySegmentName_;

    //!
    //! Flush period (forked logger uses a periodic process to flush diagnostic
    //! messages to log destination)
    //!
    boost::posix_time::time_duration flushPeriod_;

    //!
    //! Signal used to notify Forked Logger flushing process to stop running
    //!
    int stopSignal_;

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
    std::size_t messageLength_;

    //!
    //! MPMC queue length, must be a power of 2!
    //!
    std::size_t messageQueueSize_;

    //!
    //! Symbol used as a field delimiter in log message composer
    //!
    char fieldDelimiterSymbol_;

    //!
    //! Max number of attempts doing to push/pop a message into/from
    //! message queue
    //!
    std::size_t maxAttemptNumber_;

    //!
    //! CPU affinity policy applied to Forked Logger's flushing process
    //!
    Defender::Common::CPUAffinityPolicy cpuAffinityPolicy_;

    //!
    //! A set of CPU units which Forked Logger's flushing process is assigned to
    //!
    Defender::Common::CPUSet_t cpuSet_;

    //!
    //! Idle period (in cycle number) to activate force synchronization
    //!
    std::size_t idlePeriod_;
};

}  // namespace Common
}  // namespace Defender
