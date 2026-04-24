// File		:SIPMessages.h
// Author	:Victor Kovalevich
// Created	:Fri Nov 13 20:10:25 2020
#pragma once
#include "Defender/Tools/Types.h"
#include <string_view>
#include <functional>
#include <memory>
#include <limits>

namespace Defender {

namespace Tools {
class SIPParserUnit;

using Size_t = std::uint32_t;

//!
//! @ingroup sip_parser
//!
//! @brief Buffer chunk/substring
//!
struct SubStr {
    //!
    //! String/buffer offset
    //!
    Size_t start_;

    //!
    //! Substring/sub-buffer length
    //!
    Size_t len_;

    //!
    //! @brief Constructor (default)
    //!
    inline SubStr()
        : start_(0),
          len_(0) {
    }

    //!
    //! @brief Constructor
    //!
    //! @param[in] start substring/sub-buffer start offset
    //! @param[in] len substring/sub-buffer length
    //!
    inline SubStr(const Size_t start,
                  const Size_t len)
        : start_(start),
          len_(len) {
    }

    //!
    //! @brief Check if substring/sub-buffer is empty
    //!
    //! @return `true` if substring/sub-buffer length is zero
    //!
    inline bool empty() const {
        return len_ == 0;
    }

    //!
    //! @brief Construct a `string_view` instance based on given
    //!        substring/sub-buffer
    //!
    //! @param[in] baseAddr base address of main string/buffer
    //!
    //! @return resulting `string_view` instance
    //!
    inline std::string_view str(const char* baseAddr) const {
        return std::string_view(baseAddr + start_, len_);
    }

    //!
    //! @brief Construct a `string_view` instance based on given
    //!        substring/sub-buffer
    //!
    //! @param[in] base ASIO buffer instance where given substring/sub-buffer
    //!            is placed
    //!
    //! @return resulting `string_view` instance
    //!
    inline std::string_view str(const boost::asio::const_buffer& base) const {
        return std::string_view(static_cast<const char*>(base.data()) + start_, len_);
    }

    //!
    //! @brief Get substring/sub-buffer
    //!
    //! @param[in] baseAddr base address of main string/buffer
    //!
    //! @return pointer where substring/sub-buffer begins
    //!
    inline char* strStart(char* baseAddr) const {
        return baseAddr + start_;
    }

    //!
    //! @brief Get substring/sub-buffer
    //!
    //! @param[in] baseAddr base address of main string/buffer
    //!
    //! @return pointer where substring/sub-buffer begins
    //!
    inline const char* strStart(const char* baseAddr) const {
        return baseAddr + start_;
    }

    //!
    //! @brief Get substring/sub-buffer length
    //!
    //! @return substring/sub-buffer length
    //!
    inline Size_t size() const {
        return len_;
    }

    //!
    //! @brief Get substring/sub-buffer length
    //!
    //! @details this method is intended to be used with like `printf`
    //!          functions (they expect to be given a string length as an
    //!          integer value)
    //!
    //! @return substring/sub-buffer length
    //!
    inline int strLen() const {
        int res = len_;
        return res;
    }

    //!
    //! @brief Construct a string by using of given substring/sub-buffer instance
    //!
    //! @param[in] baseAddr base address of main string/buffer
    //!
    //! @return resulting string
    inline std::string toString(const char* baseAddr) const {
        return std::string(strStart(baseAddr), size());
    }

    //!
    //! @brief Reset substring/sub-buffer instance (gets it empty)
    //!
    inline void reset() {
        start_ = 0;
        len_ = 0;
    }
};

class SIPMessage {
public:

    static constexpr std::string_view CRLF = "\r\n";
    static constexpr std::size_t CRLFLength = CRLF.size();
    static constexpr std::string_view ContentLength = "Content-Length";
    static constexpr std::size_t ContentLengthLength = ContentLength.size();
    static constexpr std::size_t MessageBodySizeUNKNOWN = std::numeric_limits<std::size_t>::max();;
};

//!
//! @ingroup sip_parser
//!
//! @brief Buffer SIP Request Message class
//!
class SIPRequestMessage: public SIPMessage {
public:

    //!
    //! @brief Request part of SIP Request Message
    //!
    struct Request {
        //!
        //! SIP method
        //!
        SubStr method_;

        //!
        //! Request URI
        //!
        SubStr uri_;

        //!
        //! SIP protocol
        //!
        SubStr protocol_;

        Request() = default;

        Request& operator=(const Request&) = default;
        Request& operator=(Request&&) = default;

        //!
        //! @brief Reset (initialize) Request part of SIP Request Message
        //!
        void reset();

        //!
        //! @brief Check if Request part of SIP Request Message is empty
        //!
        //! @return `true` if Request part of SIP Request Message is empty
        //!
        operator bool() const;
    };

    using Header_t = std::pair<SubStr, SubStr>;
    using HeaderVector_t = std::vector<Header_t>;

    SIPRequestMessage() = default;
    ~SIPRequestMessage() = default;
    SIPRequestMessage(const SIPRequestMessage&) = delete;
    SIPRequestMessage(SIPRequestMessage&&) = delete;

    //!
    //! @brief Associate a buffer with SIP Request Message instance where
    //!        it is placed (e.g. a buffer with captured message)
    //!
    //! param[in] buffer ASIO buffer where SIP Request Message instance is placed
    //!
    void setBuffer(const boost::asio::const_buffer& buffer);

    //!
    //! @brief Associate a buffer with SIP Request Message instance where
    //!        it is placed (e.g. a buffer with captured message)
    //!
    //! @param[in] buffer buffer where SIP Request Message instance is placed
    //! @param[in] offset offset (some messages can be placed in the same
    //!                   buffer) where SIP Request Message is placed at
    //! @param[in] size message SIP Request Message length
    //!
    void setBuffer(const Defender::Tools::BufferSPtr_t& buffer,
                   const Size_t offset,
                   const Size_t size);

    //!
    //! @brief Associate a buffer with SIP Request Message instance where
    //!        it is placed (e.g. a buffer with captured message)
    //!
    //! @param[in] buffer buffer where SIP Request Message instance is placed
    //! @param[in] offset offset (some messages can be placed in the same
    //!                   buffer) where SIP Request Message is placed at
    //! @param[in] size message SIP Request Message length
    //!
    void setBuffer(Defender::Tools::BufferSPtr_t&& buffer,
                   const Size_t offset,
                   const Size_t size);

    //!
    //! @brief Reset SIP Request Message instance
    //!
    void reset();

    //!
    //! @brief Set Request part of SIP Request Message instance
    //!
    //! @param[in] r Request part of SIP Request Message instance
    //!
    void setRequest(const Request& r);

    //!
    //! @brief Get access to Request part of SIP Request Message instance
    //!
    //! @return Request part of SIP Request Message instance
    //!
    const Request& getRequest() const;

    //!
    //! @brief Add a SIP Header and its value
    //!
    //! @param[in] h header and its value to be added
    //!
    void addHeader(const Header_t& h);

    //!
    //! @brief Get the access to SIP headers  collected
    //!
    //! @return headers vector
    //!
    const HeaderVector_t& getHeaders() const;

    //!
    //! @brief Associate SIP message part where headers are placed
    //!
    void setHeadersBody(const SubStr& hb);

    //!
    //! @brief Get SIP Request Message part where headers are placed
    //!
    //! @return SIP Request Message buffer part where headers are placed
    //!
    const SubStr& getHeadersBody() const;

    //!
    //! @brief Associate a substring/sub-buffer where message body of SIP
    //!        Request message is placed
    //!
    //! @param[in] mb substring/sub-buffer where message body of SIP Request
    //!               message is placed
    //!
    void setMessageBody(const SubStr& mb);

    //!
    //! @brief Get the access to substring/sub-buffer where message body of SIP
    //!        Request message is placed
    //!
    //! @return substring/sub-buffer where message body of SIP Request message
    //!         is placed
    //!
    const SubStr& getMessageBody() const;

    //!
    //! @brief Set the size of message body of SIP Request Message
    //!
    //! @param[in] messageBodySize size of message body of SIP Request Message
    //!
    void setMessageBodySize(const Size_t messageBodySize);

    //!
    //! @brief Get the size of message body of SIP Request Message
    //!
    //! @return size of message body of SIP Request Message
    //!
    Size_t getMessageBodySize() const;

    //!
    //! @brief Set message(content) part size of SIP Request Message
    //!
    //! @param[in] messageSize message(content) part size of SIP Request Message
    //!
    void setMessageSize(const Size_t messageSize);

    //!
    //! @brief Get message(content) part size of SIP Request Message
    //!
    //! @return message(content) part size of SIP Request Message
    //!
    Size_t getMessageSize() const;

    //!
    //! @brief Look up a SIP header
    //!
    //! @param[in] header header to be kooked for
    //!
    //! @return pointer to the header or `nullptr` if there is no such a header
    //!         collected
    //!
    const SubStr* findHeader(const std::string& header) const;

    //!
    //! @brief Get ASIO buffer with SIP Request Message
    //!
    //! @return ASIO buffer with SIP Request Message
    //!
    const boost::asio::const_buffer& buffer() const;

    //!
    //! @brief Get a buffer with SIP Request Message
    //!
    //! @return the buffer with SIP Request Message
    //!
    const Defender::Tools::BufferSPtr_t& bufferSPtr() const;

private:
    //!
    //! ASIO buffer where SIP Request Message is placed
    //! **NOTE:** `buffer_` can either refers to a sub-buffer within
    //!           `bufferSPtr_` or any different one (in such the case
    //!           `bufferSPtr_` keeps to be empty)
    //!
    boost::asio::const_buffer buffer_;

    //!
    //! Buffer where SIP Request Message is placed
    //! **NOTE:** `buffer_` can either refers to a sub-buffer within
    //!           `bufferSPtr_` or any different one (in such the case
    //!           `bufferSPtr_` keeps to be empty)
    //!
    Defender::Tools::BufferSPtr_t bufferSPtr_;

    //!
    //! SIP Request part of SIP Request Message
    //!
    Request request_;

    //!
    //! SIP headers
    //!
    HeaderVector_t headers_;

    //!
    //! Message body part where SIP headers are placed
    //!
    SubStr headersBody_;

    //!
    //! Body of the message of SIP Request Message
    //!
    SubStr messageBody_;

    //!
    //! SIP Request Message size
    //!
    Size_t messageSize_;

    //!
    //! Size of the message of SIP Request Message
    //!
    Size_t messageBodySize_;

    friend class Defender::Tools::SIPParserUnit;
};

using SIPRequestMessagePtr_t = Defender::Tools::Pointer<SIPRequestMessage>;
using SIPRequestMessageSPtr_t = Defender::Tools::SharedPointer<SIPRequestMessage>;
using SIPRequestMessageUPtr_t = Defender::Tools::UniquePointer<SIPRequestMessage>;

//!
//! @ingroup sip_parser
//!
//! @brief SIP Response Message
//!
class SIPResponseMessage: public SIPMessage {
public:
    //!
    //! @enum ResponseStatus
    //!
    enum class ResponseStatus : std::uint16_t {
        // clang-format off
        InternalError = 500,       //!< An internal error has occurred
        ServiceUnavailable = 503,  //!< The call is confirmed
        Decline = 603              //!< The call is declined
        // clang-format on
    };

    static constexpr std::size_t UserDataLength = 40;

    //!
    //! @brief Constructor
    //!
    //! @param[in] requestMsg original SIP Request Nessage
    //!
    SIPResponseMessage(const SIPRequestMessageSPtr_t& requestMsg);

    //!
    //! @brief Constructor
    //!
    //! @param[in] status SIP Response status
    //! @param[in] requestMsg original SIP Request Nessage
    //!
    SIPResponseMessage(const ResponseStatus status,
                       const SIPRequestMessageSPtr_t& requestMsg);
    ~SIPResponseMessage() = default;
    SIPResponseMessage(const SIPResponseMessage&) = delete;
    SIPResponseMessage(SIPResponseMessage&&) = delete;

    //!
    //! @brief Get SIP Response status
    //!
    //! @return SIP Response status
    //!
    operator ResponseStatus() const;

    //!
    //! @brief Get SIP Response status
    //!
    //! @return SIP Response status
    //!
    ResponseStatus status() const;

    //!
    //! @brief Get original SIP Request Message
    //!
    //! @return original SIP Request Message
    //!
    const SIPRequestMessageSPtr_t& requestMsg() const;

    //!
    //! @brief Assign operator to set/update SIP Response status
    //!
    //! @param[in] status status value
    //!
    //! @return SIP Response Message reference
    //!
    SIPResponseMessage& operator=(const ResponseStatus status);

    //!
    //! @brief Set/add custom user data to be appended to SIP Response Message
    //!
    //! @param[in] userData custom data
    //!
    //! @return custom data
    //!
    const char* setUserData(const char* userData);

    //!
    //! @brief Get custom user data appended to SIP Response Message
    //!
    //! @return custom data
    //!
    const char* getUserData() const;

    //!
    //! @brief Serialize SIP Response message
    //!
    //! @param[in,out] buffer buffer used to place resulting image
    //! @param[in] bufferSize buffer length
    //!
    //! @return size of resulting message image or `-1` if an error occurs
    //!
    std::size_t serialize(Defender::Common::BufferPtr_t buffer,
                          const std::size_t bufferSize);

private:
    ResponseStatus status_;
    SIPRequestMessageSPtr_t requestMsg_;
    char userData_[UserDataLength + 1];
};

using SIPResponseMessagePtr_t = Defender::Tools::Pointer<SIPResponseMessage>;
using SIPResponseMessageSPtr_t = Defender::Tools::SharedPointer<SIPResponseMessage>;
using SIPResponseMessageUPtr_t = Defender::Tools::UniquePointer<SIPResponseMessage>;

}  // namespace Tools
}  // namespace Defender
