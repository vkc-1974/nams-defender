// File		:ForkedLogOStream.h
// Author	:Victor Kovalevich
// Created	:Tue Nov  3 10:49:19 +03 2020
#pragma once
#include <Defender/Common/Impl/ForkedLogBase.h>

namespace Defender {
namespace Common {

//!
//! @ingroup forked_logger
//!
//! @brief Message Consumer redirecting log messages into a stream
//!
//! @tparam MessageLength max diagnostic message length
//!
template <std::size_t MessageLength> class ForkedLoggerMessageOStreamConsumer: public ForkedLoggerMessageConsumer<MessageLength> {
public:
    using ForkedLoggerMessageConsumer_t = ForkedLoggerMessageConsumer<MessageLength>;
    using Message_t = typename ForkedLoggerMessageConsumer_t::Message_t;
    using MessageBody_t = typename ForkedLoggerMessageConsumer_t::MessageBody_t;

    //!
    //! @brief Max length of a message
    //!
    static const std::size_t MaxMessageLength;

    ForkedLoggerMessageOStreamConsumer() = delete;

    //!
    //! @brief Constructor
    //!
    //! @param[in] ioService ASIO service context
    //! @param[in] logTraits logger options
    //! @param[in] forkedLogTraits Forked Logger specific options
    //! @param[in] timestampRepresentationUnit Timestamp Representation Unit
    //! @param[in] oStream stream instance to collect diagnostic messages
    //!
    ForkedLoggerMessageOStreamConsumer(boost::asio::io_context& ioService,
                                       const Defender::Common::LogTraits& logTraits,
                                       const Defender::Common::ForkedLogTraits& forkedLogTraits,
                                       const ITimestampRepresentationUnitSPtr_t timestampRepresentationUnit,
                                       std::ostream& oStream) try
        : ForkedLoggerMessageConsumer_t(ioService,
                                        logTraits,
                                        forkedLogTraits,
                                        timestampRepresentationUnit),
          oStream_(oStream) {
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
    virtual ~ForkedLoggerMessageOStreamConsumer() override {
        oStream_.flush();
    }

private:
    //!
    //! @brief Flush a message to resulting file
    //!
    //! @param[in] pid source process PID (process ID)
    //! @param[in] msg message body
    //!
    virtual void flushMessage(const pid_t pid, const MessageBody_t& msg) override {
        const Defender::Common::LogPriority logPriority = msg.logPriority_;
        const struct timespec& timestamp = msg.timestamp_;
        const Message_t& message = msg.message_;
        const Defender::Common::LogOptions& options = this->options_;
        std::string sTimestamp;
        if (this->timestampRepresentationUnit_) {
            sTimestamp = (*(this->timestampRepresentationUnit_))(timestamp);
        }
        if (sTimestamp.empty()) {
            if (options.get<Defender::Common::LogOptions::OptionEnum::OptionThreadID>()) {
                oStream_ << this->hostName_ << this->fieldDelimiterSymbol_
                         << this->logSource_ << this->fieldDelimiterSymbol_
                         << pid << this->fieldDelimiterSymbol_
                         << msg.tid_ << this->fieldDelimiterSymbol_
                         << toString(logPriority) << this->fieldDelimiterSymbol_
                         << message.data()
                         << std::endl;
            } else {
                oStream_ << this->hostName_ << this->fieldDelimiterSymbol_
                         << this->logSource_ << this->fieldDelimiterSymbol_
                         << pid << this->fieldDelimiterSymbol_
                         << toString(logPriority) << this->fieldDelimiterSymbol_
                         << message.data()
                         << std::endl;
            }
        } else {
            if (options.get<Defender::Common::LogOptions::OptionEnum::OptionThreadID>()) {
                oStream_ << sTimestamp << this->fieldDelimiterSymbol_
                         << this->hostName_ << this->fieldDelimiterSymbol_
                         << this->logSource_ << this->fieldDelimiterSymbol_
                         << pid << this->fieldDelimiterSymbol_
                         << msg.tid_ << this->fieldDelimiterSymbol_
                         << toString(logPriority) << this->fieldDelimiterSymbol_
                         << message.data()
                         << std::endl;
            } else {
                oStream_ << sTimestamp << this->fieldDelimiterSymbol_
                         << this->hostName_ << this->fieldDelimiterSymbol_
                         << this->logSource_ << this->fieldDelimiterSymbol_
                         << pid << this->fieldDelimiterSymbol_
                         << toString(logPriority) << this->fieldDelimiterSymbol_
                         << message.data()
                         << std::endl;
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
        const Defender::Common::LogOptions& options = this->options_;

        clock_gettime(CLOCK_REALTIME, &timestamp);

        if (this->timestampRepresentationUnit_) {
            sTimestamp = (*(this->timestampRepresentationUnit_))(timestamp);
        }
        if (sTimestamp.empty()) {
            if (options.get<Defender::Common::LogOptions::OptionEnum::OptionThreadID>()) {
                oStream_ << this->hostName_ << this->fieldDelimiterSymbol_
                         << this->logSource_.c_str() << this->fieldDelimiterSymbol_
                         << getpid() << this->fieldDelimiterSymbol_
                         << Defender::Common::getTid() << this->fieldDelimiterSymbol_
                         << toString(LogPriority::Info) << this->fieldDelimiterSymbol_
                         << "Log Flushing Process to [" << pid << "] process has been stopped"
                         << std::endl;
            } else {
                oStream_ << this->hostName_ << this->fieldDelimiterSymbol_
                         << this->logSource_.c_str() << this->fieldDelimiterSymbol_
                         << getpid() << this->fieldDelimiterSymbol_
                         << toString(LogPriority::Info) << this->fieldDelimiterSymbol_
                         << "Log Flushing Process to [" << pid << "] process has been stopped"
                         << std::endl;
            }
        } else {
            if (options.get<Defender::Common::LogOptions::OptionEnum::OptionThreadID>()) {
                oStream_ << sTimestamp << this->fieldDelimiterSymbol_
                         << this->hostName_ << this->fieldDelimiterSymbol_
                         << this->logSource_.c_str() << this->fieldDelimiterSymbol_
                         << getpid() << this->fieldDelimiterSymbol_
                         << Defender::Common::getTid() << this->fieldDelimiterSymbol_
                         << toString(LogPriority::Info) << this->fieldDelimiterSymbol_
                         << "Log Flushing Process to [" << pid << "] process has been stopped"
                         << std::endl;
            } else {
                oStream_ << sTimestamp << this->fieldDelimiterSymbol_
                         << this->hostName_ << this->fieldDelimiterSymbol_
                         << this->logSource_.c_str() << this->fieldDelimiterSymbol_
                         << getpid() << this->fieldDelimiterSymbol_
                         << toString(LogPriority::Info) << this->fieldDelimiterSymbol_
                         << "Log Flushing Process to [" << pid << "] process has been stopped"
                         << std::endl;
            }
        }
        oStream_.flush();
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
            oStream_ << this->hostName_ << this->fieldDelimiterSymbol_
                     << this->logSource_.c_str() << this->fieldDelimiterSymbol_
                     << getpid() << this->fieldDelimiterSymbol_
                     << toString(LogPriority::Warn) << this->fieldDelimiterSymbol_
                     << "Parent process [" << pid << "] of Log Flushing Process [" << getpid() << "] has stopped unexpectedly"
                     << std::endl;
        } else {
            oStream_ << sTimestamp << this->fieldDelimiterSymbol_
                     << this->hostName_ << this->fieldDelimiterSymbol_
                     << this->logSource_.c_str() << this->fieldDelimiterSymbol_
                     << getpid() << this->fieldDelimiterSymbol_
                     << toString(LogPriority::Warn) << this->fieldDelimiterSymbol_
                     << "Parent process [" << pid << "] of Log Flushing Process [" << getpid() << "] has stopped unexpectedly"
                     << std::endl;
        }
        oStream_.flush();
    }

    //!
    //! Stream instance to collect diagnostic messages
    //!
    std::ostream& oStream_;
};

template <std::size_t MessageLength> const std::size_t ForkedLoggerMessageOStreamConsumer<MessageLength>::MaxMessageLength = MessageLength;
template <std::size_t MessageLength> using ForkedLoggerMessageOStreamConsumerSPtr = std::shared_ptr<ForkedLoggerMessageOStreamConsumer<MessageLength>>;

//!
//! @ingroup forked_logger
//!
//! @brief Message Producer intended to put diagnostic messages to a stream
//!
//! @tparam MessageLength max diagnostic message length
//!
template <std::size_t MessageLength> class ForkedOStreamLogger: public ForkedLogger<MessageLength> {
public:
    using ForkedMessagePipeProducer_t = ForkedMessagePipeProducer<MessageLength>;
    using ForkedLogger_t = ForkedLogger<MessageLength>;
    using MessageBody_t = typename ForkedLogger_t::MessageBody_t;
    using Message_t = typename ForkedLogger_t::Message_t;

    //!
    //! @brief Max length of a message
    //!
    static const std::size_t MaxMessageLength;

    ForkedOStreamLogger() = delete;

    //!
    //! @brief Constructor
    //!
    //! @param[in] logTraits logger options
    //! @param[in] forkedLogTraits Forked Logger specific options
    //! @param[in] cpuAffinityPolicy CPU Affinity Policy unit
    //!                              (used to spawn a Message Consumer)
    //! @param[in] oStream stream instance to collect diagnostic messages
    //! @param[in] perm access permissions to created system wide available
    //!                 shared memory segment for interprocess communications
    //!
    ForkedOStreamLogger(const Defender::Common::LogTraits& logTraits,
                        const Defender::Common::ForkedLogTraits& forkedLogTraits,
                        const Defender::Common::IProcessCPUAffinityPolicyUnitSPtr_t& cpuAffinityPolicy,
                        std::ostream& oStream,
                        const boost::interprocess::permissions& perm = boost::interprocess::permissions())
        : ForkedLogger_t(logTraits,
                         forkedLogTraits,
                         cpuAffinityPolicy,
                         perm) {
        ForkedLogger_t::startFlushingProcess([&](boost::asio::io_context& ioService) { return open(ioService,
                                                                                                   logTraits,
                                                                                                   forkedLogTraits,
                                                                                                   Defender::Common::buildTimestampRepresentationUnit(logTraits.options_),
                                                                                                   oStream); });
    }

    //!
    //! @brief Constructor
    //!
    //! @param[in] logTraits logger options
    //! @param[in] forkedLogTraits Forked Logger specific options
    //! @param[in] cpuAffinityPolicy CPU Affinity Policy unit
    //!                              (used to spawn a Message Consumer)
    //! @param[in] timestampRepresentationUnit Timestamp Representation Unit
    //! @param[in] oStream stream instance to collect diagnostic messages
    //! @param[in] perm access permissions to created system wide available
    //!                 shared memory segment for interprocess communications
    //!
    ForkedOStreamLogger(const Defender::Common::LogTraits& logTraits,
                        const Defender::Common::ForkedLogTraits& forkedLogTraits,
                        const Defender::Common::IProcessCPUAffinityPolicyUnitSPtr_t& cpuAffinityPolicy,
                        const Defender::Common::ITimestampRepresentationUnitSPtr_t& timestampRepresentationUnit,
                        std::ostream& oStream,
                        const boost::interprocess::permissions& perm = boost::interprocess::permissions())
        : ForkedLogger_t(logTraits,
                         forkedLogTraits,
                         cpuAffinityPolicy,
                         perm) {
        ForkedLogger_t::startFlushingProcess([&](boost::asio::io_context& ioService) { return open(ioService,
                                                                                                   logTraits,
                                                                                                   forkedLogTraits,
                                                                                                   timestampRepresentationUnit,
                                                                                                   oStream); });
    }

    ~ForkedOStreamLogger() = default;

private:
    using ForkedLoggerMessageConsumerSPtr_t = ForkedLoggerMessageConsumerSPtr<MessageLength>;
    using ForkedLoggerMessageOStreamConsumerSPtr_t = ForkedLoggerMessageOStreamConsumerSPtr<MessageLength>;

    //!
    //! @brief Create and spawn Message Consumer process
    //!
    //! @param[in] ioService ASIO service context
    //! @param[in] logTraits logger options
    //! @param[in] forkedLogTraits Forked Logger specific options
    //! @param[in] timestampRepresentationUnit Timestamp Representation Unit
    //! @param[in] oStream stream instance to collect diagnostic messages
    //!
    //! @return Message Consumer instance
    //!
    ForkedLoggerMessageConsumerSPtr_t open(boost::asio::io_context& ioService,
                                           const Defender::Common::LogTraits& logTraits,
                                           const Defender::Common::ForkedLogTraits& forkedLogTraits,
                                           const ITimestampRepresentationUnitSPtr_t& timestampRepresentationUnit,
                                           std::ostream& oStream) {
        return std::make_shared<typename ForkedLoggerMessageOStreamConsumerSPtr_t::element_type>(ioService,
                                                                                                 logTraits,
                                                                                                 forkedLogTraits,
                                                                                                 timestampRepresentationUnit,
                                                                                                 oStream);
    }
};

template <std::size_t MessageLength> const std::size_t ForkedOStreamLogger<MessageLength>::MaxMessageLength = MessageLength;
template <std::size_t MessageLength> using ForkedOStreamLoggerSPtr = std::shared_ptr<ForkedOStreamLogger<MessageLength>>;

}  // namespace Common
}  // namespace Defender
