// File		:ISIPProcessor.h
// Author	:Victor Kovalevich
// Created	:Fri Nov 13 20:11:58 2020
#pragma once
#include "Defender/Types.h"

namespace Defender {

//!
//! @ingroup defender_app
//!
//! @brief SIP Processor abstraction
//!
class ISIPProcessor {
public:
    //!
    //! @brief Run state
    //!
    enum class RunState : std::uint16_t {
        // clang-format off
        Unknown,    //!< Unknown state
        Waiting,    //!< SIP Processor waiting for a SIP message for processing
        Processing  //!< SIP Processor is processing a SIP message
        // clang-format on
    };

    virtual ~ISIPProcessor() = default;

    //!
    //! @brief Get current state of SIP Processor instance
    //!
    //! @return SIP Processor's state
    //!
    virtual RunState getState() const = 0;

    //!
    //! @brief Post a SIP Request Message for processing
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
    virtual void putMessage(const Defender::Tools::SIPRequestMessageSPtr_t& sipMsg,
                            const Defender::Common::Protocol_t protocol,
                            const Defender::Tools::IPAddress_t& source,
                            const std::uint16_t port,
                            Defender::Tools::SIPResponseMessageSPtr_t& sipResponse,
                            const Defender::SIPResponsePublisher_t& publisher) = 0;
};

using ISIPProcessorPtr_t = Defender::Tools::Ptr<ISIPProcessor>;
using ISIPProcessorSPtr_t = std::shared_ptr<ISIPProcessor>;
using ISIPProcessorUPtr_t = std::unique_ptr<ISIPProcessor>;

}  // namespace Defender
