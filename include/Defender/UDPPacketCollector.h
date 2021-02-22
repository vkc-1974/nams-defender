// File		:UDPPacketCollector.h
// Author	:Victor Kovalevich
// Created	:Wed Dec 16 16:41:54 2020
#pragma once
#include "Defender/Types.h"
// #include <boost/container_hash/hash.hpp>
#include <boost/functional/hash.hpp>
#include <unordered_map>

namespace Defender {

//!
//! @ingroup defender_app
//!
//! @brief UDP Packet Collector
//!
//! @details UDP/IP is not a reliable protocol; if an inbound message takes more
//!          than a single packet it requires to have a collecting unit to get
//!          and process inoming traffic in the proper way; UDP Packet Collector
//!          can be considered as a hash table used to collect and order received
//!          packet according to source side the message is sent from
//!
class UDPPacketCollector {
private:
    //!
    //! @brief UDP End Point Hash calculator
    //!
    //! @details This class provides a way to calculate a hash key to source side
    //!          UDP End Point (IP address & UDP pot number) where a UDP packet
    //!          is received from
    //!
    class UDPEndPointHash {
    public:
        UDPEndPointHash() = default;
        UDPEndPointHash(const UDPEndPointHash&) = default;
        UDPEndPointHash(UDPEndPointHash&&) = default;
        ~UDPEndPointHash() = default;

        //!
        //! @brief Calculate hash value to passed UDP End Point data
        //!        (IP address & UDP port)
        //!
        std::size_t operator()(const Defender::Tools::UDPEndPoint_t& v) const {
            std::size_t res = 0;
            const std::uint8_t* addr = reinterpret_cast<const std::uint8_t*>(v.data());
            std::size_t i = v.size();
            while (i) {
                boost::hash_combine(res, addr[i--]);
            }
            return res;
        }
    };

    //!
    //! @typedef Collection_t
    //!
    //! @brief Hash table used to order inbound UDP traffic
    //!
    using Collection_t = std::unordered_map<Defender::Tools::UDPEndPoint_t,
                                            Defender::UDPCollectionData,
                                            UDPEndPointHash>;

public:
    //!
    //! @typedef DataCollectionIterator_t
    //!
    //! @brief Iterator used to get access to hash table content
    //!
    using DataCollectionIterator_t = Collection_t::iterator;

    //!
    //! @typedef ConstDataCollectionIterator_t
    //!
    //! @brief Iterator used to get access to hash table content
    //!
    using ConstDataCollectionIterator_t = Collection_t::const_iterator;

    //!
    //! @brief Dereference operation to get a hash table element by using of
    //!        passed iterator
    //!
    //! @param[in] item iterator to be processed
    //!
    //! @return hash table element
    //!
    static Defender::UDPCollectionData& get(const DataCollectionIterator_t item);

    UDPPacketCollector() = default;
    ~UDPPacketCollector() = default;
    UDPPacketCollector(const UDPPacketCollector&) = delete;
    UDPPacketCollector(UDPPacketCollector&&) = delete;

    //!
    //! @brief Look up a hash table element by using of a UDP packet source side
    //!
    //! @param[in] endPoint UDP packet source (IP address & UDP port)
    //!
    //! @return iterator to found hash table element; if there is no such an
    //!         element present `end` value is returned (see @ref end() method)
    //!
    DataCollectionIterator_t lookUp(const Defender::Tools::UDPEndPoint_t& endPoint);

    //!
    //! @brief Look up a hash table element by using of a UDP packet source side
    //!
    //! @param[in] endPoint UDP packet source (IP address & UDP port)
    //!
    //! @return iterator to found hash table element; if there is no such an
    //!         element present `end` value is returned (see @ref end() method)
    //!
    ConstDataCollectionIterator_t lookUp(const Defender::Tools::UDPEndPoint_t& endPoint) const;

    //!
    //! @brief Get `end` iterator value
    //!
    //! @return `end` iterator value that can be considered as `out of scope`
    //!         reference
    //!
    DataCollectionIterator_t end();

    //!
    //! @brief Get `end` iterator value
    //!
    //! @return `end` iterator value that can be considered as `out of scope`
    //!         reference
    //!
    ConstDataCollectionIterator_t end() const;

    //!
    //! @brief Add new element into hash table; it is expected that calling
    //!        procedure examines if there is an entry with the same hash in
    //!        the table (see @ref lookUp() and @ref end() methods)
    //!
    //! @param[in] data data to be put into the table
    //!
    void put(const Defender::UDPCollectionData& data);

    //!
    //! @brief Erase specified hash table element
    //!
    //! @param[in] item iterator to the element to be removed
    //! @param[in] cancelTimers boolean flag if deadline timer kept in deleted
    //!                         element should be canceled
    //!
    void erase(const DataCollectionIterator_t item, const bool cancelTimers = true);

    //!
    //! @brief Clean up hash table
    //!
    //! @param[in] cancelTimers boolean flag if deadline timers kept in hash
    //!                         table entries should be canceled
    //!
    void clean(const bool cancelTimers = true);

private:
    //!
    //! Hash table to order inbound UDP traffic
    //!
    Collection_t dataCollection_;
};

}  // namespace Defender
