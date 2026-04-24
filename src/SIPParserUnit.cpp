// File		:SIPParserUnit.cpp
// Author	:Victor Kovalevich
// Created	:Wed Nov 18 14:20:56 2020
#include "Defender/Tools/SIPParserUnit.h"
#include "Defender/Common/ForkedLog.h"
#include <boost/lexical_cast.hpp>
#include <algorithm>
#include <cctype>
#include <functional>
#include <utility>

namespace {

}

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace Defender {
namespace Tools {

///// const std::string SIPParserUnit::CRLF("\r\n");

SIPParserUnit::ParseState SIPParserUnit::processChunk(const boost::asio::const_buffer& buffer,
                                                      std::size_t& processedSize,
                                                      SIPRequestMessage& resMsg) {
    tid_t tid = getTid();
    ParseState state = ParseState::Error;

    //
    // Implemented algorithm is based on following approach:
    // * NOTE  I: it is expected that buffer size is greater or equal to a
    //            message size; if the parsee reaches the end of a  buffer but
    //            cannot complite working (as message's part is missing) it
    //            causes an exception to be thrown; a customer has to increase
    //            buffer  size in application configuration!
    // * NOTE II: message data structure SIPRequestMessage is given the ownership
    //            over the buffer just after parse operation completes properly;
    //            until message is not parsed completely all references to the
    //            elements should not be considered as reliable!
    //
    // * a message is placed at the begin of passed buffer;
    // * if passed buffer contains just a part of a message processor returns
    //   ParseState::PartiallyParsed code; that causes calling procedure to
    //   repeat data receiving if passed buffer contains a message completely
    //   (message parser can reach the buffer's end) extracted message gets being
    //   the owner of such a buffer;
    // * if passed buffer contains a message and a part of another one calling
    //   routine creates another buffer, copies a part of not parsered message
    //   there and uses such the new buffer for following processing;

    //
    // A part of passed buffer has been processed but SIP message request type
    // has not been recognized yet; it means an issue may has occurred
    if (buffer.size() == 0) {
        // clang-format off
        GL_FORKED_LOG_EMERGT(tid,
                             "[%s:%u]: internal issue, "
                             "unexpected size of passed buffer [0], "
                             "empy buffer is not supported",
                             __FILE__,
                             __LINE__);
        // clang-format on
        return ParseState::Error;
    }

    GL_FORKED_LOG_DEBUGT(tid,
                         "Passed buffer size: [%lu], processed part: [%lu]",
                         buffer.size(),
                         processedSize);
    //
    // SIP request type has not been recognized yet, try to parse it
    if (resMsg.getRequest() == false) {
        if (processedSize > 0) {
            //
            // Even a part of the buffer was processed SIP request was not
            // recognized yet; an isssue occurred

            // clang-format off
            GL_FORKED_LOG_EMERGT(tid,
                                 "[%s:%u]: internal issue, "
                                 "unexpected size of processed buffer part [%lu], "
                                 "zero is expected",
                                 __FILE__,
                                 __LINE__,
                                 processedSize);
            // clang-format on
            return ParseState::Error;
        }

        if ((state = extractMessageRequest(buffer,
                                           processedSize,
                                           resMsg.request_)) != ParseState::Ok) {
            return state;
        }
    }

    //
    // Parser is ready to process message's headers
    const auto& hb = resMsg.getHeadersBody();

    if (hb.empty()) {
        const std::size_t hbStart = processedSize;
        if ((state = extractMessageHeaders(buffer,
                                           processedSize,
                                           resMsg)) != ParseState::Ok) {
            return state;
        }
        const std::size_t hbFinish = processedSize;
        const std::size_t hbLength = hbFinish - hbStart;
        // clang-format off
        GL_FORKED_LOG_DEBUGT(tid,
                             "All message headers have been processed; "
                             "message header body [%lu/%lu/%lu]",
                             hbStart,
                             hbFinish,
                             hbLength);
        // clang-format on

        //
        // Set up message's state that all header have been read/processed properly
        resMsg.setHeadersBody(SubStr(static_cast<Size_t>(hbStart),
                                     static_cast<Size_t>(hbLength)));
    }

    //
    // Check if all message's headers have been processed already (in other
    // words all headers with trailing CRLF have been processed);
    // NOTE: According to RFC3261 (SIP spec) if a message body is absent zero
    // "Content-Length" value must be used
    std::size_t msgBodySize = resMsg.getMessageBodySize();

    if (msgBodySize == 0) {
        //
        // Passed message has been processed completly, it does not contains
        // message body part
        std::size_t restBufferSize = buffer.size() - resMsg.getMessageSize();

        // clang-format off
        GL_FORKED_LOG_DEBUGT(tid,
                             "[%s:%u]: message processing is over, "
                             "message size: [%u], "
                             "message body is missing, "
                             "buffer rest: [%lu]",
                             __FILE__,
                             __LINE__,
                             resMsg.getMessageSize(),
                             restBufferSize);
        // clang-format on

        return ParseState::Ok;
    }

    //
    // "Content-Length" header has been read, message body is expected;
    // trailing part of read/passed buffer is considered as a SIP message
    // body; such the part should contain at least the amount of bytes
    const std::size_t bufferRestPartSize = buffer.size() - processedSize;

    if (bufferRestPartSize >= msgBodySize) {
        const char* baseAddr = static_cast<const char*>(buffer.data());
        const SubStr msgBody(processedSize, msgBodySize);
        resMsg.setMessageBody(msgBody);
        resMsg.setMessageSize(processedSize + msgBody.size());
        GL_FORKED_LOG_DEBUGT(tid,
                             "SIP message body[%lu]: [%.*s]",
                             msgBodySize,
                             msgBody.strLen(),
                             msgBody.strStart(baseAddr));
        // clang-format off
        GL_FORKED_LOG_DEBUGT(tid,
                             "[%s:%u]: message processing is over, "
                             "message size: [%u], "
                             "buffer rest: [%lu]",
                             __FILE__,
                             __LINE__,
                             resMsg.getMessageSize(),
                             buffer.size() - resMsg.getMessageSize());
        // clang-format on
        processedSize += msgBodySize;
        return ParseState::Ok;
    }

    // clang-format off
    GL_FORKED_LOG_DEBUGT(tid,
                         "[%s:%u]: message body has not been received completely yet, "
                         "processed message size: [%lu], "
                         "expected message body size: [%lu], "
                         "buffer size: [%lu], "
                         "buffer rest: [%lu]",
                         __FILE__,
                         __LINE__,
                         processedSize,
                         msgBodySize,
                         buffer.size(),
                         bufferRestPartSize);
    // clang-format on

    return ParseState::PartiallyParsed;
}

SIPParserUnit::ParseState SIPParserUnit::extractMessageRequest(const boost::asio::const_buffer& buffer,
                                                               std::size_t& processedSize,
                                                               SIPRequestMessage::Request& msgRequest) {
    //
    // SIP reqest consists of three space separated parts:
    // * request type;
    // * SIP URI;
    // * SIP protocol id;
    tid_t tid = getTid();
    const char* baseAddr = static_cast<const char*>(buffer.data());
    const SubStr bufferChunk(processedSize,
                             buffer.size() - processedSize);
    const auto bufferChunkBegin = bufferChunk.strStart(baseAddr);
    const auto bufferChunkEnd = bufferChunk.strStart(baseAddr) + bufferChunk.size();
    auto eol = std::search(bufferChunkBegin,
                           bufferChunkEnd,
                           SIPMessage::CRLF.cbegin(),
                           SIPMessage::CRLF.cend());
    if (eol == bufferChunkEnd) {
        // clang-format off
        GL_FORKED_LOG_DEBUGT(tid,
                             "[%s:%u]: cannot find CRLF in passed buffer, "
                             "SIP request type cannot be recognized yet",
                             __FILE__,
                             __LINE__);
        // clang-find on
        return ParseState::PartiallyParsed;
    }

    const std::size_t chunkSize = eol - bufferChunkBegin;
    const SubStr chunk(processedSize, chunkSize);

    auto isSpace = [&](const char& c) {
        return std::isspace(c);
    };

    const auto chunkBegin = chunk.strStart(baseAddr);
    const auto chunkEnd = chunk.strStart(baseAddr) + chunk.size();
    auto itRequestBegin = std::find_if_not(chunkBegin, chunkEnd, isSpace);
    if (itRequestBegin == chunkEnd) {
        GL_FORKED_LOG_ERRORT(tid,
                             "Unable to recognize/extract SIP request from the message [%.*s]",
                             chunk.strLen(),
                             chunk.strStart(baseAddr));
        return ParseState::Error;
    }

    auto itRequestEnd = std::find_if(itRequestBegin, chunkEnd, isSpace);
    if (itRequestEnd == chunkEnd) {
        GL_FORKED_LOG_ERRORT(tid,
                             "Improper format of SIP request in the message [%.*s]",
                             chunk.strLen(),
                             chunk.strStart(baseAddr));
        return ParseState::Error;
    }

    msgRequest.method_ = SubStr(itRequestBegin - chunkBegin + processedSize,
                                itRequestEnd - itRequestBegin);

    auto itURIBegin = std::find_if_not(itRequestEnd + 1, chunkEnd, isSpace);
    if (itRequestBegin == chunkEnd) {
        GL_FORKED_LOG_ERRORT(tid,
                             "Unable to recognize/extract SIP URI from the message [%.*s]",
                             chunk.strLen(),
                             chunk.strStart(baseAddr));
        return ParseState::Error;
    }

    auto itURIEnd = std::find_if(itURIBegin + 1, chunkEnd, isSpace);
    if (itURIEnd == chunkEnd) {
        GL_FORKED_LOG_ERRORT(tid,
                             "Improper format of SIP URI in the message [%.*s]",
                             chunk.strLen(),
                             chunk.strStart(baseAddr));
        return ParseState::Error;
    }

    msgRequest.uri_ = SubStr(itURIBegin - chunkBegin + processedSize,
                             itURIEnd - itURIBegin);

    auto itProtocolBegin = std::find_if_not(itURIEnd + 1, chunkEnd, isSpace);
    if (itRequestBegin == chunkEnd) {
        GL_FORKED_LOG_ERRORT(tid,
                             "Unable to recognize/extract SIP Protocol from the message [%.*s]",
                             chunk.strLen(),
                             chunk.strStart(baseAddr));
        return ParseState::Error;
    }

    auto itProtocolEnd = std::find_if(itProtocolBegin + 1, chunkEnd, isSpace);

    msgRequest.protocol_ = SubStr(itProtocolBegin - chunkBegin + processedSize,
                                  itProtocolEnd - itProtocolBegin);

    // clang-fomat off
    GL_FORKED_LOG_DEBUGT(tid,
                         "SIP request: [%.*s][%.*s][%.*s]",
                         msgRequest.method_.strLen(), msgRequest.method_.strStart(baseAddr),
                         msgRequest.uri_.strLen(), msgRequest.uri_.strStart(baseAddr),
                         msgRequest.protocol_.strLen(), msgRequest.protocol_.strStart(baseAddr));
    // clang-format on

    processedSize += chunkSize + SIPMessage::CRLFLength;

    return ParseState::Ok;
}

SIPParserUnit::ParseState SIPParserUnit::extractMessageHeaders(const boost::asio::const_buffer& buffer,
                                                               std::size_t& processedSize,
                                                               SIPRequestMessage& resMsg) {
    tid_t tid = getTid();
    ParseState res = ParseState::Error;
    const char* baseAddr = static_cast<const char*>(buffer.data());

    auto isSpace = [&](const char& c) {
        return std::isspace(c);
    };

    while (true) {
        SubStr chunk(processedSize,
                     buffer.size() - processedSize);
        const auto chunkBegin = chunk.strStart(baseAddr);
        const auto chunkEnd = chunk.strStart(baseAddr) + chunk.size();
        auto eol = std::search(chunkBegin,
                               chunkEnd,
                               SIPMessage::CRLF.cbegin(),
                               SIPMessage::CRLF.cend());
        if (eol == chunkEnd) {
            // clang-format off
            GL_FORKED_LOG_DEBUGT(tid,
                                 "[%s:%u]: cannot find CRLF in passed buffer, "
                                 "a SIP header cannot be recognized yet",
                                 __FILE__,
                                 __LINE__);
            // clang-format on
            return ParseState::PartiallyParsed;
        }
        if (eol == chunkBegin) {
            //
            // Empty line with trailing CRLF can be considered as
            // the finalization of message's headers
            processedSize += SIPMessage::CRLFLength;

            // clang-format off
            GL_FORKED_LOG_DEBUGT(tid,
                                 "[%s:%u]: SIP message's headers have been read (finalizing CRLF), "
                                 "buffer size: [%lu], processed part: [%lu]",
                                 __FILE__,
                                 __LINE__,
                                 buffer.size(),
                                 processedSize);
            // clang-format on

            return ParseState::Ok;
        }

        auto itHeaderNameBegin = std::find_if_not(chunkBegin, eol, isSpace);
        if (itHeaderNameBegin == eol) {
            // clang-format off
            GL_FORKED_LOG_ERRORT(tid,
                                 "[%s:%u]: improper/unsupported SIP header [%.*s] "
                                 "(consisting of just spaces)",
                                 __FILE__,
                                 __LINE__,
                                 static_cast<int>(eol - chunkBegin),
                                 chunkBegin);
            // clang-format on

            return ParseState::Error;
        }
        auto itHeaderNameEnd = std::find_if(itHeaderNameBegin,
                                            eol,
                                            std::bind(std::equal_to<char>(),
                                                      std::placeholders::_1,
                                                      ':'));
        if (itHeaderNameEnd == eol) {
            // clang-format off
            GL_FORKED_LOG_ERRORT(tid,
                                 "[%s:%u]: improper/unsupported SIP header [%.*s] "
                                 "(no delimiter)",
                                 __FILE__,
                                 __LINE__,
                                 static_cast<int>(eol - chunkBegin),
                                 chunkBegin);
            // clang-formaton
            return ParseState::Error;
        }
        if (itHeaderNameBegin == itHeaderNameEnd) {
            // clang-formaton off
            GL_FORKED_LOG_ERRORT(tid,
                                 "[%s:%u]: improper/unsupported SIP header [%.*s] "
                                 "(empty header name)",
                                 __FILE__,
                                 __LINE__,
                                 static_cast<int>(eol - chunkBegin),
                                 chunkBegin);
            // clang-format on
            return ParseState::Error;
        }

        auto itHeaderValueBegin = std::find_if_not(itHeaderNameEnd + 1,
                                                   eol,
                                                   isSpace);

        SubStr headerName(itHeaderNameBegin - chunkBegin + processedSize,
                          itHeaderNameEnd - itHeaderNameBegin);
        SubStr headerValue(itHeaderValueBegin - chunkBegin + processedSize,
                           eol - itHeaderValueBegin);
        // clang-format off
        GL_FORKED_LOG_DEBUGT(tid,
                             "SIP header: [%.*s][%.*s]",
                             headerName.strLen(),
                             headerName.strStart(baseAddr),
                             headerValue.strLen(),
                             headerValue.strStart(baseAddr));
        // clang-format on

        resMsg.addHeader({headerName, headerValue});

        std::size_t hLen = headerName.strLen();
        if (hLen == SIPRequestMessage::ContentLengthLength &&
            strncmp(headerName.strStart(baseAddr),
                    SIPRequestMessage::ContentLength.data(),
                    hLen) == 0) {
            resMsg.setMessageBodySize(boost::lexical_cast<std::size_t>(std::string(headerValue.strStart(baseAddr),
                                                                                   headerValue.size())));
        }

        processedSize += eol - itHeaderNameBegin + SIPMessage::CRLFLength;
    }
    return res;
}

}  // namespace Tools
}  // namespace Defender
