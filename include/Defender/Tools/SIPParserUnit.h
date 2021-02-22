// File		:SIPParserUnit.h
// Author	:Victor Kovalevich
// Created	:Wed Nov 18 14:07:37 2020
#pragma once
#include "Defender/Tools/SIPMessages.h"

//!
//! @defgroup sip_parser Parser to process SIP messages
//!

namespace Defender {
namespace Tools {
//!
//! @ingroup sip_parser
//!
//! @brief Parser unit intended to process SIP messages
//!
class SIPParserUnit {
public:
    //!
    //! SIP protocol specific `end-of-line` sequence
    //!
    static const std::string CRLF;

    //!
    //! @brief Message parsing state
    enum class ParseState : std::size_t {
        // clang-format off
        Ok,               //!< Opeartion completed successfully
        PartiallyParsed,  //!< A partially parsed message has been recognized
        Error             //!< An issue has occured
        // clang-format on
    };

    SIPParserUnit() = default;
    SIPParserUnit(const SIPParserUnit&) = delete;
    SIPParserUnit(SIPParserUnit&&) = delete;
    ~SIPParserUnit() = default;

    //!
    //! @brief Process a data chunk with a SIP message part
    //!
    //! @param[in] buffer buffer to be processed
    //! @param[in] processedSize size of the buffer parsed successfully
    //! @param[in] resMsg resulting SIP Request message data structure to
    //!                   be populated
    //!
    //! @return opearation state
    //!
    ParseState processChunk(const boost::asio::const_buffer& buffer,
                            std::size_t& processedSize,
                            Defender::Tools::SIPRequestMessage& resMsg);

private:
    //!
    //! @brief Extract SIP request part from passed buffer
    //!
    //! @param[in] buffer buffer to be processed
    //! @param[in] processedSize size of the buffer parsed successfully
    //! @param[in] msgType resulting request part of SIP Request message data
    //!                    structure to be populated
    //!
    //! @return opearation state
    //!
    ParseState extractMessageRequest(const boost::asio::const_buffer& buffer,
                                     std::size_t& processedSize,
                                     Defender::Tools::SIPRequestMessage::Request& msgType);

    //!
    //! @brief Extract SIP message header(s) from passed buffer
    //!
    //! @param[in] buffer buffer to be processed
    //! @param[in] processedSize size of the buffer parsed successfully
    //! @param[in] resMsg resulting SIP Request message data structure to
    //!                   be populated
    //!
    //! @return opearation state
    //!
    ParseState extractMessageHeaders(const boost::asio::const_buffer& buffer,
                                     std::size_t& processedSize,
                                     Defender::Tools::SIPRequestMessage& resMsg);
};

}  // namespace Tools
}  // namespace Defender
