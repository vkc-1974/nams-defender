// File		:ForkedLogFile.h
// Author	:Victor Kovalevich
// Created	:Tue Nov  3 10:56:14 +03 2020
#pragma once
#include "Defender/Common/Impl/ForkedLogBase.h"
#include <filesystem>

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
    ForkedLoggerMessageFileConsumer(boost::asio::io_context& ioService,
                                    const Defender::Common::LogTraits& logTraits,
                                    const Defender::Common::ForkedLogTraits& forkedLogTraits,
                                    const ITimestampRepresentationUnitSPtr_t timestampRepresentationUnit,
                                    const std::filesystem::path& logFileName) try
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
            auto error = std::format("Unable to open log file [{}] due to occurred error [{}][{}]",
                                     logFileName.string(),
                                     errno,
                                     strerror(errno));
            throw std::runtime_error(std::move(error));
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
                        this->forkedLogTraits_.hostName_.c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        this->logTraits_.logSource_.c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        pid,
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        msg.tid_,
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        toString(logPriority).c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        message.data());

            } else {
                fprintf(file_,
                        "%s%c%s%c%d%c%d%c%s%c%s\n",
                        this->forkedLogTraits_.hostName_.c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        this->logTraits_.logSource_.c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        pid,
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        msg.tid_,
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        toString(logPriority).c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        message.data());
            }
        } else {
            if (options.get<Defender::Common::LogOptions::OptionEnum::OptionThreadID>()) {
                fprintf(file_,
                        "%s%c%s%c%s%c%d%c%d%c%s%c%s\n",
                        sTimestamp.c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        this->forkedLogTraits_.hostName_.c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        this->logTraits_.logSource_.c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        pid,
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        msg.tid_,
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        toString(logPriority).c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        message.data());
            } else {
                fprintf(file_,
                        "%s%c%s%c%s%c%d%c%s%c%s\n",
                        sTimestamp.c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        this->forkedLogTraits_.hostName_.c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        this->logTraits_.logSource_.c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        pid,
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        toString(logPriority).c_str(),
                        this->forkedLogTraits_.fieldDelimiterSymbol_,
                        message.data());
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
                    this->forkedLogTraits_.hostName_.c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    this->logTraits_.logSource_.c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    getpid(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    toString(LogPriority::Info).c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    pid);
        } else {
            fprintf(file_,
                    "%s%c%s%c%s%c%d%c%s%cLog Flushing Process to [%d] process has been stopped\n",
                    sTimestamp.c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    this->forkedLogTraits_.hostName_.c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    this->logTraits_.logSource_.c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    getpid(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    toString(LogPriority::Info).c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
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
                    this->forkedLogTraits_.hostName_.c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    this->logTraits_.logSource_.c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    getpid(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    toString(LogPriority::Warn).c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    pid,
                    getpid());
        } else {
            fprintf(file_,
                    "%s%c%s%c%s%c%d%c%s%c"
                    "Parent process [%d] of Log Flushing Process [%d] has stopped unexpectedly\n",
                    sTimestamp.c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    this->forkedLogTraits_.hostName_.c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    this->logTraits_.logSource_.c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    getpid(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    toString(LogPriority::Warn).c_str(),
                    this->forkedLogTraits_.fieldDelimiterSymbol_,
                    pid,
                    getpid());
        }
        fflush(file_);
    }

    //!
    //! Path to resulting file
    //!
    std::filesystem::path logFileName_;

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
    //! @param[in] logFileName file to store collected files
    //! @param[in] perm access permissions to created system wide available
    //!                 shared memory segment for interprocess communications
    //!
    ForkedFileLogger(const Defender::Common::LogTraits& logTraits,
                     const Defender::Common::ForkedLogTraits& forkedLogTraits,
                     const std::filesystem::path& logFileName,
                     const boost::interprocess::permissions& perm = boost::interprocess::permissions())
        : ForkedLogger_t(logTraits,
                         forkedLogTraits,
                         perm) {
        ForkedLogger_t::startFlushingProcess([&](boost::asio::io_context& ioService) { return open(ioService,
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
    //! @param[in] timestampRepresentationUnit Timestamp Representation Unit
    //! @param[in] logFileName file to store collected files
    //! @param[in] perm access permissions to created system wide available
    //!                 shared memory segment for interprocess communications
    //!
    ForkedFileLogger(const Defender::Common::LogTraits& logTraits,
                     const Defender::Common::ForkedLogTraits& forkedLogTraits,
                     const Defender::Common::ITimestampRepresentationUnitSPtr_t& timestampRepresentationUnit,
                     const std::filesystem::path& logFileName,
                     const boost::interprocess::permissions& perm = boost::interprocess::permissions())
        : ForkedLogger_t(logTraits,
                         forkedLogTraits,
                         perm) {
        ForkedLogger_t::startFlushingProcess([=, this](boost::asio::io_context& ioService) {
            return open(ioService,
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
    ForkedLoggerMessageConsumerSPtr_t open(boost::asio::io_context& ioService,
                                           const Defender::Common::LogTraits& logTraits,
                                           const Defender::Common::ForkedLogTraits& forkedLogTraits,
                                           const Defender::Common::ITimestampRepresentationUnitSPtr_t& timestampRepresentationUnit,
                                           const std::filesystem::path& logFileName) {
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
