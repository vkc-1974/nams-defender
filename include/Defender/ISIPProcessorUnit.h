// File		:ISIPProcessorUnit.h
// Author	:Victor Kovalevich
// Created	:Sat Nov 14 03:05:03 2020
#pragma once
#include "Defender/Types.h"

namespace Defender {

//!
//! @ingroup defender_app
//!
//! @brief SIP Processor Unit abstraction
//!
//! @details Given abstract class provides public interfaces to be implemented
//!          by a class SIP Listener puts incomming SIP Request Message to for
//!          processing
//!
class ISIPProcessorUnit {
public:
    virtual ~ISIPProcessorUnit() = default;

    //!
    //! @brief Put a SIP Request Message for processing
    //!
    //! @param[in] sipMsg SIP Request Message to be processed
    //! @param[in] protocol Protocol type the request has been received via
    //!                     (TCP or UDP)
    //! @param[in] source IP address of source side
    //! @param[in] port TCP or UDP port number of source side
    //! @param[in] publisher functor used to publish the response
    //!
    virtual void putMessage(const Defender::Tools::SIPRequestMessageSPtr_t& sipMsg,
                            const Defender::Common::Protocol_t protocol,
                            const Defender::Tools::IPAddress_t& source,
                            const std::uint16_t port,
                            const Defender::SIPResponsePublisher_t& publisher) = 0;
};

using ISIPProcessorUnitPtr_t = Defender::Tools::Ptr<ISIPProcessorUnit>;
using ISIPProcessorUnitSPtr_t = std::shared_ptr<ISIPProcessorUnit>;
using ISIPProcessorUnitUPtr_t = std::unique_ptr<ISIPProcessorUnit>;

}  // namespace Defender
