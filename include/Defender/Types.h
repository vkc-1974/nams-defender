// File		:Defender/Types.h
// Author	:Victor Kovalevich
// Created	:Wed Dec 16 23:23:26 2020
#pragma once
#include "Defender/Tools/SIPMessages.h"

namespace Defender {

//!
//! @ingroup defender_app
//!
//! @typedef SIPResponsePublisher_t
//!
//! @brief A functor representing a routine used to publish a SIP response once
//!        message processing is over
//!
using SIPResponsePublisher_t = std::function<void(Defender::Tools::SIPResponseMessageSPtr_t)>;

//!
//! @ingroup defender_app
//!
//! @struct UDPCollectionData
//!
//! @brief Request processing context used for UDP/IP based communications
//!
//! @details `UDPCollectionData` represents processing context for a SIP message
//!          received via UDP/IP communication;
//!          as UDP/IP communication is connectionless it is necessary to keep
//!          processing context (parts of inbound SIP messages, partially parsed
//!          SIP message etc.) to solve possible consistency issues as UDP/IP is
//!          not a reliable protocol and cannot guarantee UDP packet delivery
//!          order (in other words if a message is quite large and takes more
//!          than a single packet the messages sent from different source sites
//!          can be mixed); discussed context unit allows to process inbound
//!          packages in the proper order
//!
struct UDPCollectionData {
    //!
    //! @ingroup defender_app
    //!
    //! @brief Constructor
    //!
    //! @param[in] endPoint source peer address inbound SIP message is received
    //!                     from
    //! @param[in] sipMsg partially populated SIP message
    //! @param[in] buffer buffer containing the parts of inbound SIP message
    //! @param[in] bufferOffset offset value where new data can be write into `buffer`
    //! @param[in] processedSize a part of received data successfully processed
    //!                          by SIP parser
    //! @param[in] lastMsgOffset offset value where processed SIP message image
    //!                          is started from;
    //! @param[in] timer deadline time used to receive inbound messages (if a
    //!                  message takes more than a single packet) or send a
    //!                  response
    //!
    inline UDPCollectionData(const Defender::Tools::UDPEndPointSPtr_t& endPoint,
                             const Defender::Tools::SIPRequestMessageSPtr_t& sipMsg,
                             const Defender::Tools::BufferSPtr_t& buffer,
                             std::size_t bufferOffset,
                             std::size_t processedSize,
                             std::size_t lastMsgOffset,
                             const Defender::Tools::DeadlineTimerSPtr_t& timer)
        : endPoint_(endPoint),
          sipMsg_(sipMsg),
          buffer_(buffer),
          bufferOffset_(bufferOffset),
          processedSize_(processedSize),
          lastMsgOffset_(lastMsgOffset),
          timer_(timer) {
    }

    UDPCollectionData() = delete;
    UDPCollectionData(const UDPCollectionData&) = default;
    UDPCollectionData(UDPCollectionData&&) = default;
    ~UDPCollectionData() = default;

    //!
    //! @brief Source peer address inbound SIP message is received from
    //!
    Defender::Tools::UDPEndPointSPtr_t endPoint_;

    //!
    //! @brief Partially populated SIP message
    //!
    Defender::Tools::SIPRequestMessageSPtr_t sipMsg_;

    //!
    //! @brief Buffer containing the parts of inbound SIP message
    //!
    Defender::Tools::BufferSPtr_t buffer_;

    //!
    //! @brief Offset value where new data can be write into `buffer`
    //!
    std::size_t bufferOffset_;

    //!
    //! @brief A part of received data successfully processed by SIP parser
    //!
    std::size_t processedSize_;

    //!
    //! @brief Offset value where processed SIP message image is started from
    //!
    std::size_t lastMsgOffset_;

    //!
    //! @brief Deadline time used to receive inbound messages (if a message
    //!        takes more than a single packet) or send a response
    //!
    Defender::Tools::DeadlineTimerSPtr_t timer_;
};

}  // namespace Defender
