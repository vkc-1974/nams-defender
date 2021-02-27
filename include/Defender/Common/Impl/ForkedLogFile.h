// File		:ForkedLogFile.h
// Author	:Victor Kovalevich
// Created	:Tue Nov  3 10:56:14 +03 2020
#pragma once
#include "Defender/Common/Impl/ForkedLogBase.h"

namespace Defender {
namespace Common {

//!
//! @ingroup forked_logger
//!
//! @brief Message Consumer redirecting log messages into a file
//!
//! @tparam MessageLength max diagnostic message length
//!
template <std::size_t MessageLength> class ForkedLoggerMessageFileConsumer: public ForkedLoggerMessageConsumer<MessageLength> {
public:
    using ForkedLoggerMessageConsumer_t = ForkedLoggerMessageConsumer<MessageLength>;
    using MessageBody_t = typename ForkedLoggerMessageConsumer_t::MessageBody_t;
    using Message_t = typename ForkedLoggerMessageConsumer_t::Message_t;

    //!
    //! @brief Max length of a message
    //!
    static const std::size_t MaxMessageLength;

    ForkedLoggerMessageFileConsumer() = delete;

    //!
    //! @brief Constructor
    //!
    //! @param[in] ioService ASIO service context
    //! @param[in] logTraits logger options
    //! @param[in] forkedLogTraits Forked Logger specific options
    //! @param[in] timestampRepresentationUnit Timestamp Representation Unit
    //! @param[in] logFileName file to store collected files
    //!
    ForkedLoggerMessageFileConsumer(boost::asio::io_service& ioService,
                                    const Defender::Common::LogTraits& logTraits,
                                    const Defender::Common::ForkedLogTraits& forkedLogTraits,
                                    const ITimestampRepresentationUnitSPtr_t timestampRepresentationUnit,
                                    const boost::filesystem::path& logFileName) try
        : ForkedLoggerMessageConsumer_t(ioService,
                                        logTraits,
                                        forkedLogTraits,
                                        timestampRepresentationUnit),
          logFileName_(logFileName),
          file_(nullptr) {
        static const char* truncateMode = "w";
        static const char* appendMode = "a+";
        const char* mode = appendMode;
        if (logTraits.options_.get<LogOptions::OptionEnum::OptionFileTruncate>()) {
            mode = truncateMode;
        }
        if ((file_ = std::fopen(logFileName.c_str(), mode)) == nullptr) {
            std::ostringstream os;
            os << "Unable to open log file ["
               << logFileName
               << "] due to occurred error ["
               << strerror(errno)
               << "]";
            throw std::runtime_error(os.str());
        }
    } catch (const std::exception& excp) {
        fprintf(stderr,
                "%s[%d]: STD exception: [%s]\n",
                __FUNCTION__,
                getpid(),
                excp.what());
        throw;
    } catch (const boost::exception& excp) {
        fprintf(stderr,
                "%s[%d]: BOOST exception: [%s]\n",
                __FUNCTION__,
                getpid(),
                boost::diagnostic_information(excp).c_str());
        throw;
    } catch (...) {
        fprintf(stderr,
                "%s[%d]: Unknown/unsupported exception\n",
                __FUNCTION__,
                getpid());
        throw;
    }

    //!
    //! @brief Destructor
    //!
    virtual ~ForkedLoggerMessageFileConsumer() override {
#ifdef HAVE_SYNCFS
        syncfs(fileno(file_));
#endif  // HAVE_SYNCFS
        std::fclose(file_);
    }

private:
    //!
    //! @brief Do flushing of destination file
    //!
    virtual void idleFlush() override {
        std::fflush(file_);
    }

    //!
    //! @brief Flush a message to resulting file
    //!
    //! @param[in] pid source process PID (process ID)
    //! @param[in] msg message body
    //!
    virtual void flushMessage(const pid_t pid, const MessageBody_t& msg) override {
        const LogPriority logPriority = msg.logPriority_;
        const struct timespec& timestamp = msg.timestamp_;
        const Message_t& message = msg.message_;
        const Defender::Common::LogOptions& options = this->options_;
        std::string sTimestamp;

        if (this->timestampRepresentationUnit_) {
            sTimestamp = (*(this->timestampRepresentationUnit_))(timestamp);
        }

        if (sTimestamp.empty()) {
            if (options.get<Defender::Common::LogOptions::OptionEnum::OptionThreadID>()) {
                fprintf(file_,
                        "%s%c %s%c %d%c %d%c %s%c %s\n",
                        this->hostName_.c_str(),
                        this->fieldDelimiterSymbol_,
                        this->logSource_.c_str(),
                        this->fieldDelimiterSymbol_,
                        pid,
                        this->fieldDelimiterSymbol_,
                        msg.tid_,
                        this->fieldDelimiterSymbol_,
                        toString(logPriority).c_str(),
                        this->fieldDelimiterSymbol_,
                        message);

            } else {
                fprintf(file_,
                        "%s%c%s%c%d%c%d%c%s%c%s\n",
                        this->hostName_.c_str(),
                        this->fieldDelimiterSymbol_,
                        this->logSource_.c_str(),
                        this->fieldDelimiterSymbol_,
                        pid,
                        this->fieldDelimiterSymbol_,
                        msg.tid_,
                        this->fieldDelimiterSymbol_,
                        toString(logPriority).c_str(),
                        this->fieldDelimiterSymbol_,
                        message);
            }
        } else {
            if (options.get<Defender::Common::LogOptions::OptionEnum::OptionThreadID>()) {
                fprintf(file_,
                        "%s%c%s%c%s%c%d%c%d%c%s%c%s\n",
                        sTimestamp.c_str(),
                        this->fieldDelimiterSymbol_,
                        this->hostName_.c_str(),
                        this->fieldDelimiterSymbol_,
                        this->logSource_.c_str(),
                        this->fieldDelimiterSymbol_,
                        pid,
                        this->fieldDelimiterSymbol_,
                        msg.tid_,
                        this->fieldDelimiterSymbol_,
                        toString(logPriority).c_str(),
                        this->fieldDelimiterSymbol_,
                        message);
            } else {
                fprintf(file_,
                        "%s%c%s%c%s%c%d%c%s%c%s\n",
                        sTimestamp.c_str(),
                        this->fieldDelimiterSymbol_,
                        this->hostName_.c_str(),
                        this->fieldDelimiterSymbol_,
                        this->logSource_.c_str(),
                        this->fieldDelimiterSymbol_,
                        pid,
                        this->fieldDelimiterSymbol_,
                        toString(logPriority).c_str(),
                        this->fieldDelimiterSymbol_,
                        message);
            }
        }
    }

    //!
    //! @brief Flush finalizing message to resulting file
    //!
    //! @param[in] pid source process PID (process ID)
    //!
    virtual void flushFinalMessage(const pid_t pid) override {
        struct timespec timestamp;
        std::string sTimestamp;

        clock_gettime(CLOCK_REALTIME, &timestamp);

        if (this->timestampRepresentationUnit_) {
            sTimestamp = (*(this->timestampRepresentationUnit_))(timestamp);
        }

        if (sTimestamp.empty()) {
            fprintf(file_,
                    "%s%c%s%c%d%c%s%cLog Flushing Process to [%d] process has been stopped\n",
                    this->hostName_.c_str(),
                    this->fieldDelimiterSymbol_,
                    this->logSource_.c_str(),
                    this->fieldDelimiterSymbol_,
                    getpid(),
                    this->fieldDelimiterSymbol_,
                    toString(LogPriority::Info).c_str(),
                    this->fieldDelimiterSymbol_,
                    pid);
        } else {
            fprintf(file_,
                    "%s%c%s%c%s%c%d%c%s%cLog Flushing Process to [%d] process has been stopped\n",
                    sTimestamp.c_str(),
                    this->fieldDelimiterSymbol_,
                    this->hostName_.c_str(),
                    this->fieldDelimiterSymbol_,
                    this->logSource_.c_str(),
                    this->fieldDelimiterSymbol_,
                    getpid(),
                    this->fieldDelimiterSymbol_,
                    toString(LogPriority::Info).c_str(),
                    this->fieldDelimiterSymbol_,
                    pid);
        }
        fflush(file_);
    }

    //!
    //! @brief Flush finalizing message if Message Producer process has stopped
    //! running unexpectedly (e.g. due to a crash occurred)
    //!
    //! @param[in] pid source process (Message Producer) PID (process ID)
    //!
    virtual void flushParentExitedMessage(const pid_t pid) override {
        struct timespec timestamp;
        std::string sTimestamp;
        // const pid_t pid = this->segmentData_->getProducer();

        clock_gettime(CLOCK_REALTIME, &timestamp);

        if (this->timestampRepresentationUnit_) {
            sTimestamp = (*(this->timestampRepresentationUnit_))(timestamp);
        }
        if (sTimestamp.empty()) {
            fprintf(file_,
                    "%s%c%s%c%d%c%s%c"
                    "Parent process [%d] of Log Flushing Process [%d] has stopped unexpectedly\n",
                    this->hostName_.c_str(),
                    this->fieldDelimiterSymbol_,
                    this->logSource_.c_str(),
                    this->fieldDelimiterSymbol_,
                    getpid(),
                    this->fieldDelimiterSymbol_,
                    toString(LogPriority::Warn).c_str(),
                    this->fieldDelimiterSymbol_,
                    pid,
                    getpid());
        } else {
            fprintf(file_,
                    "%s%c%s%c%s%c%d%c%s%c"
                    "Parent process [%d] of Log Flushing Process [%d] has stopped unexpectedly\n",
                    sTimestamp.c_str(),
                    this->fieldDelimiterSymbol_,
                    this->hostName_.c_str(),
                    this->fieldDelimiterSymbol_,
                    this->logSource_.c_str(),
                    this->fieldDelimiterSymbol_,
                    getpid(),
                    this->fieldDelimiterSymbol_,
                    toString(LogPriority::Warn).c_str(),
                    this->fieldDelimiterSymbol_,
                    pid,
                    getpid());
        }
        fflush(file_);
    }

    //!
    //! Path to resulting file
    //!
    boost::filesystem::path logFileName_;

    //!
    //! Resulting file descriptor
    //!
    FILE* file_;
};

template <std::size_t MessageLength> const std::size_t ForkedLoggerMessageFileConsumer<MessageLength>::MaxMessageLength = MessageLength;
template <std::size_t MessageLength> using ForkedLoggerMessageFileConsumerSPtr = std::shared_ptr<ForkedLoggerMessageFileConsumer<MessageLength>>;

//!
//! @ingroup forked_logger
//!
//! @brief Message Producer intended to put diagnostic messages into a file
//!
//! @tparam MessageLength max diagnostic message length
//!
template <std::size_t MessageLength> class ForkedFileLogger: public ForkedLogger<MessageLength> {
public:
    using ForkedLogger_t = ForkedLogger<MessageLength>;
    using MessageBody_t = typename ForkedLogger_t::MessageBody_t;
    using Message_t = typename ForkedLogger_t::Message_t;

    static const std::size_t MaxMessageLength;

    ForkedFileLogger() = delete;

    //!
    //! @brief Constructor
    //!
    //! @param[in] logTraits logger options
    //! @param[in] forkedLogTraits Forked Logger specific options
    //! @param[in] cpuAffinityPolicy CPU Affinity Policy unit
    //!                              (used to spawn a Message Consumer)
    //! @param[in] logFileName file to store collected files
    //! @param[in] perm access permissions to created system wide available
    //!                 shared memory segment for interprocess communications
    //!
    ForkedFileLogger(const Defender::Common::LogTraits& logTraits,
                     const Defender::Common::ForkedLogTraits& forkedLogTraits,
                     const Defender::Common::IProcessCPUAffinityPolicyUnitSPtr_t& cpuAffinityPolicy,
                     const boost::filesystem::path& logFileName,
                     const boost::interprocess::permissions& perm = boost::interprocess::permissions())
        : ForkedLogger_t(logTraits,
                         forkedLogTraits,
                         cpuAffinityPolicy,
                         perm) {
        ForkedLogger_t::startFlushingProcess([&](boost::asio::io_service& ioService) { return open(ioService,
                                                                                                   logTraits,
                                                                                                   forkedLogTraits,
                                                                                                   Defender::Common::buildTimestampRepresentationUnit(logTraits.options_),
                                                                                                   logFileName); });
    }

    //!
    //! @brief Constructor
    //!
    //! @param[in] logTraits logger options
    //! @param[in] forkedLogTraits Forked Logger specific options
    //! @param[in] cpuAffinityPolicy CPU Affinity Policy unit
    //!                              (used to spawn a Message Consumer)
    //! @param[in] timestampRepresentationUnit Timestamp Representation Unit
    //! @param[in] logFileName file to store collected files
    //! @param[in] perm access permissions to created system wide available
    //!                 shared memory segment for interprocess communications
    //!
    ForkedFileLogger(const Defender::Common::LogTraits& logTraits,
                     const Defender::Common::ForkedLogTraits& forkedLogTraits,
                     const Defender::Common::IProcessCPUAffinityPolicyUnitSPtr_t& cpuAffinityPolicy,
                     const Defender::Common::ITimestampRepresentationUnitSPtr_t& timestampRepresentationUnit,
                     const boost::filesystem::path& logFileName,
                     const boost::interprocess::permissions& perm = boost::interprocess::permissions())
        : ForkedLogger_t(logTraits,
                         forkedLogTraits,
                         cpuAffinityPolicy,
                         perm) {
        ForkedLogger_t::startFlushingProcess([=](boost::asio::io_service& ioService) { return open(ioService,
                                                                                                   logTraits,
                                                                                                   forkedLogTraits,
                                                                                                   timestampRepresentationUnit,
                                                                                                   logFileName); });
    }

    virtual ~ForkedFileLogger() override = default;

private:
    using ForkedLoggerMessageConsumerSPtr_t = ForkedLoggerMessageConsumerSPtr<MessageLength>;
    using ForkedLoggerMessageFileConsumerSPtr_t = ForkedLoggerMessageFileConsumerSPtr<MessageLength>;

    //!
    //! @brief Create and spawn Message Consumer process
    //!
    //! @param[in] ioService ASIO service context
    //! @param[in] logTraits logger options
    //! @param[in] forkedLogTraits Forked Logger specific options
    //! @param[in] timestampRepresentationUnit Timestamp Representation Unit
    //! @param[in] logFileName file to store collected files
    //!
    //! @return Message Consumer instance
    //!
    ForkedLoggerMessageConsumerSPtr_t open(boost::asio::io_service& ioService,
                                           const Defender::Common::LogTraits& logTraits,
                                           const Defender::Common::ForkedLogTraits& forkedLogTraits,
                                           const Defender::Common::ITimestampRepresentationUnitSPtr_t& timestampRepresentationUnit,
                                           const boost::filesystem::path& logFileName) {
        // fprintf(stderr,
        //         "%s[%d]\n",
        //         __FUNCTION__,
        //         getpid());
        auto res = std::make_shared<typename ForkedLoggerMessageFileConsumerSPtr_t::element_type>(ioService,
                                                                                                  logTraits,
                                                                                                  forkedLogTraits,
                                                                                                  timestampRepresentationUnit,
                                                                                                  logFileName);
        // fprintf(stderr,
        //         "%s[%d]: [%p]\n",
        //         __FUNCTION__,
        //         getpid(),
        //         res.get());
        return res;
    }
};

template <std::size_t MessageLength> const std::size_t ForkedFileLogger<MessageLength>::MaxMessageLength = MessageLength;
template <std::size_t MessageLength> using ForkedFileLoggerSPtr = std::shared_ptr<ForkedFileLogger<MessageLength>>;

}  // namespace Common
}  // namespace Defender
