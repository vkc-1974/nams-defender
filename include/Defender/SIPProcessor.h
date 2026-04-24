// File		:SIPProcessor.h
// Author	:Victor Kovalevich
// Created	:Fri Nov 13 20:25:33 2020
#pragma once
#include "Defender/Common/Utils.h"
#include "Defender/Tools/SIPProcessorCfgTools.h"
#include "Defender/Tools/DBConnectionCfgTools.h"
#include "Defender/ISIPProcessor.h"

namespace Defender {

//!
//! @ingroup defender_app
//!
//! @brief Class implementing a SIP Processor unit
//!
//! @details SIP Processor unit is spawned in a separate thread, captured
//!          SIP messages posted by main Defender Application (SIP Listener),
//!          does validation operation, prepares an answer (SIP Response
//!          Message) and posts it back to main Defender Application (SIP
//!          Listener); in the turn Defender Application (SIP Listener) sends
//!          the response back to source side
//!
class SIPProcessor: public Defender::ISIPProcessor,
                    public Defender::Common::Stopable {
public:
    //!
    //! @brief Constructor
    //!
    //! @param[in] listCfg SIP Processor coniguration
    //! @param[in] dbCfg DB Connection configuration
    //!
    SIPProcessor(const Defender::Tools::SIPProcessorConfig& listCfg,
                 const Defender::Tools::DBConectionConfig& dbCfg);

    //!
    //! @brief Destructor
    //!
    ~SIPProcessor();

    SIPProcessor() = delete;
    SIPProcessor(const SIPProcessor&) = delete;
    SIPProcessor(SIPProcessor&&) = delete;

    //!
    //! @brief Get run state
    //!
    //! @details Implementation of @ref Defender::ISIPProcessor interface
    //!
    //! @return unit's run state
    //!
    ISIPProcessor::RunState getState() const override;

    //!
    //! @brief Post a SIP Request Message for processing
    //!
    //! @details This method is intended to be invoked by main Defender
    //!          Application (SIP Listener) once new inbound message has been
    //!          received and parsed; once SIP Processor completes request
    //!          processing it invokes passed `publisher` functor and pass
    //!          the response back to main Defender Application (SIP Listener)
    //!          to be retransmitted back to request source side
    //!
    //! @param[in] sipMsg SIP Request Message to be processed
    //! @param[in] protocol Protocol type the request has been received via
    //!                     (TCP or UDP)
    //! @param[in] source IP address of source side
    //! @param[in] port TCP or UDP port number of source side
    //! @param[in] sipResponse SIP Response Message to be populated by SIP
    //!                        Processor unit
    //! @param[in] publisher functor used to publish the response
    //!
    void putMessage(const Defender::Tools::SIPRequestMessageSPtr_t& sipMsg,
                    const Defender::Common::Protocol_t protocol,
                    const Defender::Tools::IPAddress_t& source,
                    const std::uint16_t port,
                    Defender::Tools::SIPResponseMessageSPtr_t& sipResponse,
                    const Defender::SIPResponsePublisher_t& publisher) override;

    //!
    //! @brief Start SIP Proessor unit running
    //!
    //! @details Overriding of @ref Defender::Common::Stopable
    //!
    void start() override;

    //!
    //! @brief Stop SIP Proessor unit running
    //!
    //! @details Overriding of @ref Defender::Common::Stopable
    //!
    void stop() override;

private:
    //!
    //! @brief Posted task to stop SIP Processor unit
    //!
    void doStop();

    //!
    //! @brief Begin a SIP Request Message processing iteration
    //!
    void beginIteration();

    //!
    //! @brief Finalize a SIP Request Message processing iteration
    //!
    void finalizeIteration();

    //!
    //! @brief Process an inbound SIP Request Message
    //!
    //! @param[in] sipMsg SIP Request Message to be processed
    //! @param[in] protocol Protocol type the request has been received via
    //!                     (TCP or UDP)
    //! @param[in] source IP address of source side
    //! @param[in] port TCP or UDP port number of source side
    //! @param[in] sipResponse SIP Response Message to be populated by SIP
    //!                        Processor unit
    //! @param[in] publisher functor used to publish the response
    //!
    void processMessage(const Defender::Tools::SIPRequestMessageSPtr_t sipMsg,
                        const Defender::Common::Protocol_t protocol,
                        const Defender::Tools::IPAddress_t source,
                        const std::uint16_t port,
                        Defender::Tools::SIPResponseMessageSPtr_t sipResponse,
                        const Defender::SIPResponsePublisher_t publisher);

    //!
    //! ASIO service context
    //!
    boost::asio::io_context ioService_;

    //
    // Worker guard (too keep `ioService_` in active state even there are no tasks
    // available)
    boost::asio::executor_work_guard<boost::asio::io_context::executor_type> workGuard_;

    //!
    //! SIP Processor configuration
    //!
    const Defender::Tools::SIPProcessorConfig& listCfg_;

    //!
    //! DB Connection configuration
    //!
    const Defender::Tools::DBConectionConfig& dbCfg_;

    //!
    //! Run state
    //!
    std::atomic<ISIPProcessor::RunState> state_;

    //!
    //! SIP Processor PID (process ID)
    //!
    pid_t pid_;

    //!
    //! SIP Processor TID (thread ID)
    //!
    pid_t tid_;
};

using SIPProcessorPtr_t = std::add_pointer_t<SIPProcessor>;
using SIPProcessorSPtr_t = std::shared_ptr<SIPProcessor>;
using SIPProcessorUPtr_t = std::unique_ptr<SIPProcessor>;

}  // namespace Defender
