// File		:Types.h
// Author	:Victor Kovalevich
// Created	:Tue Oct 27 19:18:27 2020
#pragma once
#ifndef BOOST_DATE_TIME_POSIX_TIME_STD_CONFIG
#define BOOST_DATE_TIME_POSIX_TIME_STD_CONFIG
#endif  // !BOOST_DATE_TIME_POSIX_TIME_STD_CONFIG

#include "Defender/DefenderConfigure.h"
#include <net/ethernet.h>
#include <boost/asio.hpp>
#include <format>
#include <memory>
#include <array>
#include <concepts>
#include <type_traits>

//!
//! @defgroup common Wide used data structures and routines
//!

//
// Note: if you would like to use your own Forked Logger you have to define
//       USE_CUSTOM_FORKED_LOGGER_USER_DEFINED_HEADER macro and set up your own
//       accessor to global logger instance  via FORKED_LOGGER_ACCESS_CALL
//       macro; please consult header file and test applications enumerated
//       below for more details:
//       * include/Defender/Common/Impl/ForkedLoggerWrapper.h
#ifndef USE_CUSTOM_FORKED_LOGGER_USER_DEFINED_HEADER
#ifdef FORKED_LOGGER_ACCESS_CALL
#error "USE_CUSTOM_FORKED_LOGGER_USER_DEFINED_HEADER macro should be defined before FORKED_LOGGER_ACCESS_CALL"
#endif  // FORKED_LOGGER_ACCESS_CALL
#define FORKED_LOGGER_ACCESS_CALL Defender::Common::GlobalForkedLoggerManager::get()
#else
#ifndef FORKED_LOGGER_ACCESS_CALL
#error "FORKED_LOGGER_ACCESS_CALL should be defined after USE_CUSTOM_FORKED_LOGGER_USER_DEFINED_HEADER"
#endif  // !FORKED_LOGGER_ACCESS_CALL
#endif  // USE_CUSTOM_FORKED_LOGGER_USER_DEFINED_HEADER

#define ENUM_TO_STR(ENUM) std::string(#ENUM)

namespace Defender {
namespace Common {

//!
//! @ingroup common
//!
//! @brief Represent an enumerator as underlying integer (C++11 specific)
//!
//! @tparam E enumerator type
//!
template <typename E> constexpr auto
toIntegral(E e) -> typename std::underlying_type<E>::type {
    return static_cast<typename std::underlying_type<E>::type>(e);
}

#ifndef __linux__
#ifndef ETH_ALEN
#define ETH_ALEN 6
#endif  //  !ETH_ALEN
#endif  //  __linux__

//!
//! @ingroup common
//!
//! @typedef EthernetAddress_t
//!
//! @brief Ethernet Address data structure
//!
//! @details Given structure implements 6 byte length MAC/Ethernet address
//!
using EthernetAddress_t = std::array<uint8_t, ETH_ALEN>;

#define PROTOCOL_DEF(p, s) p,
#define PROTOCOL_DEFS        \
    PROTOCOL_DEF(UDP, "udp") \
    PROTOCOL_DEF(TCP, "tcp")

//!
//! @ingroup common
//!
//! @enum Protocol_t
//!
//! @brief Protocol types
//!
//! @details Represent protocol types used by network communications:
//!
//! @var Protocol_t::UDP
//! UDP/IP protocol
//!
//! @var Protocol_t::TCP
//! TCP/IP protocol
//!
enum class Protocol_t : int {
    PROTOCOL_DEFS
};

//!
//! @ingroup common
//!
//! @brief Represent a Protocol_t enumerator in string format
//!
//! @details Given function allows to represent a @ref Defender::Common::Protocol_t
//!          enumerator value in human readable format
//!
//! @param[in] protocol protocol value to be processed
//!
//! @return a string eqaual to passed @ref Defender::Common::Protocol_t value
//!
const char* toString(const Protocol_t protocol);

//!
//! @ingroup common
//!
//! @brief Network communication point (address & protocol)
//!
//! @details This data structure encapsulates a set of attributes used to specify
//!          a network communication point (network IP address/port & protocol)
//!
//! @var AddressData::address_
//! IP address
//!
//! @var AddressData::port_
//! UDP/TCP port number
//!
//! @var AddressData::protocol_
//! Communication protocol:
//! * *UDP/IP*
//! * *TCP/IP*
//!
struct AddressData {
    static constexpr std::uint16_t PortAny = 0;

    //!
    //! @ingroup common
    //!
    //! @brief Default constructor
    //!
    inline AddressData()
        : address_(),
          port_(PortAny),
          protocol_(Protocol_t::UDP) {
    }

    //!
    //! @ingroup common
    //!
    //! @brief Constructor
    //!
    //! @param[in] address  IP address
    //! @param[in] port     TCP/UDP port number
    //! @param[in] protocol Network communication protocol
    //!
    inline AddressData(const boost::asio::ip::address& address,
                       const std::uint16_t port,
                       const Protocol_t protocol)
        : address_(address),
          port_(port),
          protocol_(protocol) {
    }

    AddressData(const AddressData&) = default;
    AddressData(AddressData&&) = default;

    //!
    //! @ingroup common
    //!
    //! @brief Compare operator
    //!
    //! @param[in] o object to be comared with given one
    //!
    //! @return `true` if passed object `o` is equal to given one; `false` if
    //!         compared objects re different
    //!
    inline bool operator==(const AddressData& o) const {
        if (this == &o) {
            return true;
        }
        return (address_ == o.address_ &&
                port_ == o.port_ &&
                protocol_ == o.protocol_);
    }

    //!
    //! @ingroup common
    //!
    //! @brief `operator bool()` checks if given object contains a proper IP
    //!        address
    //!
    //! @return `true` if given object contains a proper IP address; `false` if
    //!         the object is not initialized
    //!
    inline operator bool() const {
        return address_ != boost::asio::ip::address();
    }

    //!
    //! @ingroup common
    //!
    //! @brief `operator string()` represents network communication data in human
    //!        readable format
    //!
    //! @return a string representing network communication data in human
    //!         readable format
    //!
    inline operator std::string() const {
        return std::format("{}:{}/{}",
                           address_.to_string(),
                           port_,
                           toString(protocol_));
    }

    boost::asio::ip::address address_;
    std::uint16_t port_;
    Protocol_t protocol_;
};

using AddressData_t = AddressData;
using AddressDataSPtr_t = std::shared_ptr<AddressData_t>;

using BufferPtr_t = std::byte*;

template<typename T> concept IsPtr = std::is_pointer_v<T>;

template<typename T> concept IsSharedPtr = requires {
    typename T::element_type;
    requires std::is_same_v<T, std::shared_ptr<typename T::element_type>>;
};

template<typename T> concept IsUniquePtr = requires {
    typename T::element_type;
    requires std::is_same_v<T, std::unique_ptr<typename T::element_type, typename T::deleter_type>>;
};

}  // namespace Common
}  // namespace Defender
