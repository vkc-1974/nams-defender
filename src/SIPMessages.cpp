// File		:SIPMessages.cpp
// Author	:Victor Kovalevich
// Created	:Wed Nov 18 14:19:26 2020
#include "Defender/Tools/SIPMessages.h"
#include <limits>
#include <algorithm>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace {
}

namespace Defender {
namespace Tools {
const std::string SIPRequestMessage::ContentLength = "Content-Length";
const std::size_t SIPRequestMessage::MessageBodySizeUNKNOWN = std::numeric_limits<std::size_t>::max();
const std::string SIPRequestMessage::CRLF("\r\n");
const std::size_t SIPRequestMessage::CRLFLength = SIPRequestMessage::CRLF.length();

void SIPRequestMessage::Request::reset() {
    new (&method_) SubStr();
    new (&uri_) SubStr();
    new (&protocol_) SubStr();
}

SIPRequestMessage::Request::operator bool() const {
    return (!method_.empty() &&
            !uri_.empty() &&
            !protocol_.empty());
}

void SIPRequestMessage::setBuffer(const boost::asio::const_buffer& buffer) {
    bufferSPtr_.reset();
    buffer_ = buffer;
    GL_FORKED_LOG_DEBUGT(getTid(),
                         "Associate buffer [%p][%lu] with SIP message [%p]",
                         static_cast<const void*>(buffer_.data()),
                         buffer_.size(),
                         static_cast<const void*>(this));
}

void SIPRequestMessage::setBuffer(const Defender::Tools::BufferSPtr_t& buffer,
                                  const Size_t offset,
                                  const Size_t size) {
    bufferSPtr_ = buffer;
    buffer_ = boost::asio::buffer(bufferSPtr_.get() + offset, size);
    GL_FORKED_LOG_DEBUGT(getTid(),
                         "Associate bufferSPtr [%p: [%p/%lu][%u/%u]] with SIP message [%p]",
                         static_cast<const void*>(&bufferSPtr_),
                         static_cast<const void*>(bufferSPtr_.get()),
                         bufferSPtr_.use_count(),
                         offset,
                         size,
                         static_cast<const void*>(this));
}

void SIPRequestMessage::setBuffer(Defender::Tools::BufferSPtr_t&& buffer,
                                  const Size_t offset,
                                  const Size_t size) {
    bufferSPtr_ = buffer;
    buffer_ = boost::asio::buffer(bufferSPtr_.get() + offset, size);
    GL_FORKED_LOG_DEBUGT(getTid(),
                         "Assign SIP message [%p] to bufferSPtr [%p: [%p][%u/%u]]",
                         static_cast<const void*>(this),
                         static_cast<const void*>(&bufferSPtr_),
                         static_cast<const void*>(bufferSPtr_.get()),
                         offset,
                         size);
}

void SIPRequestMessage::reset() {
    new (&buffer_) boost::asio::const_buffer();
    request_.reset();
    headers_.clear();
    messageBody_.reset();
    messageSize_ = 0;
}
void SIPRequestMessage::setRequest(const SIPRequestMessage::Request& r) {
    request_ = r;
}

const SIPRequestMessage::Request& SIPRequestMessage::getRequest() const {
    return request_;
}

void SIPRequestMessage::addHeader(const SIPRequestMessage::Header_t& h) {
    headers_.emplace_back(h);
}

const SIPRequestMessage::HeaderVector_t& SIPRequestMessage::getHeaders() const {
    return headers_;
}

void SIPRequestMessage::setHeadersBody(const SubStr& hb) {
    headersBody_ = hb;
}

const SubStr& SIPRequestMessage::getHeadersBody() const {
    return headersBody_;
}

void SIPRequestMessage::setMessageBody(const SubStr& mb) {
    messageBody_ = mb;
}

const SubStr& SIPRequestMessage::getMessageBody() const {
    return messageBody_;
}

void SIPRequestMessage::setMessageBodySize(const Size_t messageBodySize) {
    messageBodySize_ = messageBodySize;
}

Size_t SIPRequestMessage::getMessageBodySize() const {
    return messageBodySize_;
}

void SIPRequestMessage::setMessageSize(const Size_t messageSize) {
    messageSize_ = messageSize;
}

Size_t SIPRequestMessage::getMessageSize() const {
    return messageSize_;
}

const SubStr* SIPRequestMessage::findHeader(const std::string& header) const {
    const SubStr* res = nullptr;
    const char* base = static_cast<const char*>(buffer_.data());
    if (base) {
        auto func = [&](const HeaderVector_t::value_type& o) {
            const std::size_t len = o.first.size();
            if (len != header.length()) {
                return false;
            }
            if (strncmp(o.first.strStart(base), header.c_str(), len) == 0) {
                res = &o.second;
                return true;
            }
            return false;
        };
        std::find_if(headers_.begin(), headers_.end(), func);
    }
    return res;
}

const boost::asio::const_buffer& SIPRequestMessage::buffer() const {
    return buffer_;
}

const BufferSPtr_t& SIPRequestMessage::bufferSPtr() const {
    return bufferSPtr_;
}

const std::string SIPResponseMessage::CRLF("\r\n");
const std::size_t SIPResponseMessage::CRLFLength = SIPResponseMessage::CRLF.length();

SIPResponseMessage::SIPResponseMessage(const SIPRequestMessageSPtr_t& requestMsg)
    : status_(ResponseStatus::InternalError),
      requestMsg_(requestMsg) {
    userData_[0] = '\0';
}

SIPResponseMessage::SIPResponseMessage(const SIPResponseMessage::ResponseStatus status,
                                       const SIPRequestMessageSPtr_t& requestMsg)
    : status_(status),
      requestMsg_(requestMsg) {
    userData_[0] = '\0';
}

SIPResponseMessage::operator SIPResponseMessage::ResponseStatus() const {
    return status_;
}

SIPResponseMessage::ResponseStatus SIPResponseMessage::status() const {
    return status_;
}

SIPResponseMessage& SIPResponseMessage::operator=(const SIPResponseMessage::ResponseStatus status) {
    status_ = status;
    return *this;
}

const SIPRequestMessageSPtr_t& SIPResponseMessage::requestMsg() const {
    return requestMsg_;
}

const char* SIPResponseMessage::getUserData() const {
    return userData_;
}

const char* SIPResponseMessage::setUserData(const char* userData) {
    snprintf(userData_,
             sizeof(userData_),
             "%40s",
             userData);
    return userData_;
}

std::size_t SIPResponseMessage::serialize(Defender::Common::BufferPtr_t outBuffer,
                                          const std::size_t outBufferSize) {
    GL_FORKED_LOG_DEBUGT(getTid(),
                         "SIPResponseMessage::serialize(%p, %lu): [%p]",
                         static_cast<const void*>(outBuffer),
                         outBufferSize,
                         static_cast<const void*>(this));

    std::size_t res = std::numeric_limits<std::size_t>::max();

    if (!requestMsg_->bufferSPtr()) {
        GL_FORKED_LOG_ERRORT(getTid(),
                             "%s",
                             "SIP Requeest message body LOST!");
        return res;
    }

    const auto& baseBuffer = requestMsg_->buffer();
    const char* baseAddr = static_cast<const char*>(baseBuffer.data());
    char* b = reinterpret_cast<char*>(outBuffer);
    std::size_t size = outBufferSize;
    std::size_t r = 0;
    const auto& request = requestMsg_->getRequest();

    r = snprintf(b,
                 size,
                 "%.*s %hu OK%s",
                 request.protocol_.strLen(),
                 request.protocol_.strStart(baseAddr),
                 toIntegral(status_),
                 CRLF.c_str());

    res = 0;

    res += r;
    b += r;
    size -= r;

    std::size_t l = strlen(userData_);

    if (l) {
        r = snprintf(b,
                     size,
                     "Content-Type: text/plain%s"
                     "Content-Length: %lu%s"
                     "%s"
                     "%-40s",
                     CRLF.c_str(),
                     l,
                     CRLF.c_str(),
                     CRLF.c_str(),
                     userData_);
    } else {
        r = snprintf(b,
                     size,
                     "%s",
                     CRLF.c_str());
    }

    res += r;

    return res;
}

}  // namespace Tools
}  // namespace Defender
