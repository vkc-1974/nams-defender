// File		:MPMCBoundedQueue.h
// Author	:Victor Kovalevich
// Created	:Tue Oct 27 22:32:55 +03 2020
#pragma once
#include "Defender/Common/Types.h"
#include <atomic>
#include <cassert>
#include <limits>
#include <memory>
#include <utility>
#include <new>
#include <type_traits>
#include <stdexcept>

//
// TBD: add using appropriate STL macro!
//
// #ifndef BOOST_ATOMIC_INT32_LOCK_FREE
// #error "INT32 is not atomic lock free"
// #endif
//
// #ifndef BOOST_ATOMIC_INT64_LOCK_FREE
// #error "INT64 is not atomic lock free"
// #endif

#ifdef MPMC_BOUNDED_QUEUE_CACHE_LINE_SIZE
#undef MPMC_BOUNDED_QUEUE_CACHE_LINE_SIZE
#endif  // MPMC_BOUNDED_QUEUE_CACHE_LINE_SIZE

#define MPMC_BOUNDED_QUEUE_CACHE_LINE_SIZE 64

namespace Defender {
namespace Common {

//!
//! @ingroup forked_logger
//!
//! @brief Aligned storage data type
//!
//! @tparam Type data type to be kept in the storage
//!
template <class Type> struct alignas(alignof(Type)) AlignedStorage {
    static_assert(alignof(Type) <= alignof(std::max_align_t),
                  "Over-aligned queue storage is not supported by shared memory allocator");

    std::byte data_[sizeof(Type)];

    //!
    //! @brief Construct an object in the storage
    //!
    //! @param[in] args constructor arguments
    //!
    //! @return reference to the constructed object
    //!
    template <class... Args>
    inline Type& construct(Args&&... args) {
        return *std::construct_at(reinterpret_cast<Type*>(data_),
                                  std::forward<Args>(args)...);
    }

    //!
    //! @brief Destroy an object previously constructed in the storage
    //!
    inline void destroy() noexcept {
        std::destroy_at(std::launder(reinterpret_cast<Type*>(data_)));
    }

    //!
    //! @brief Access an object previously constructed in the storage
    //!
    //! @note Calling this method before construct() is undefined behavior
    //!
    inline Type& value() noexcept
    {
        return *std::launder(reinterpret_cast<Type*>(data_));
    }

    inline const Type& value() const noexcept
    {
        return *std::launder(reinterpret_cast<const Type*>(data_));
    }
};

//!
//! @ingroup forked_logger
//!
//! @brief  MPMC Lock-Free Queue element type
//!
//! @tparam Type data type to be kept in the queue
//!
template <class Type> struct MPMCBQueueNode {
    using Type_t = Type;

    static_assert(std::atomic<std::size_t>::is_always_lock_free,
                  "std::atomic<std::size_t> must be always lock-free for interprocess queue");

    //!
    //! Queue element content
    //!
    Type_t data_;

    //!
    //! Element sequence number
    //!
    std::atomic<std::size_t> seq_;
};

//!
//! @ingroup forked_logger
//!
//! @brief MPMC Lock-Free Queue aligned element type straits
//!
//! @tparam Type data type to be kept in the queue
//!
template <class Type> struct AlignedMPMCBQueueNodeStraights {
    //!
    //! MPMC Queue element content type
    //!
    using Type_t = Type;

    //!
    //! MPMC Queue element type
    //!
    using Node_t = MPMCBQueueNode<Type>;

    //!
    //! MPMC Queue aligned element type
    //!
    using AlignedNodeStorage_t = AlignedStorage<Node_t>;

    //!
    //! Memory allocator used to manage MPMC Queue elements
    //!
    using AlignedNodeStorageAllocator_t = std::allocator<AlignedNodeStorage_t>;
};

//!
//! @ingroup forked_logger
//!
//! @brief MPMC (Multy Producers - Multy Customers) Lock-Free Queue (#2)
//!
//! @details Orinal version is available here
//!          https://github.com/mstump/queues/blob/master/include/mpmc-bounded-queue.hpp
//!
//!          **NOTE**: please consult original code to validate synchronization
//!                    mode values not to affect queue performance characteristics
//!
//! @tparam Type data type to be managed by the queue
//! @tparam Allocator allocator to allocate memory segment where queue is placed
//!
template <class Type,
          class AlignedNodeStorageAllocator = typename AlignedMPMCBQueueNodeStraights<Type>::AlignedNodeStorageAllocator_t>
class MPMCBoundedQueue {
public:
    //!
    //! MPMC Queue element content type
    //!
    using Type_t = typename AlignedMPMCBQueueNodeStraights<Type>::Type_t;

    //!
    //! MPMC Queue aligned element type
    //!
    using Node_t = typename AlignedMPMCBQueueNodeStraights<Type>::Node_t;

    //!
    //! MPMC Queue aligned content storage
    //!
    using AlignedNodeStorage_t = typename AlignedMPMCBQueueNodeStraights<Type>::AlignedNodeStorage_t;

    //!
    //! Memory allocator used to manage MPMC Queue elements
    //!
    using AlignedNodeStorageAllocator_t = AlignedNodeStorageAllocator;

    MPMCBoundedQueue() = delete;

    //!
    //! @brief Constructor (initialize new queue)
    //!
    //! @param[in] capacity queue capacity, should be a power of 2 and at least 2
    //! @param[in] allocator allacator used to manage queue elements
    //!
    inline MPMCBoundedQueue(const std::size_t capacity,
                             const AlignedNodeStorageAllocator_t& allocator = AlignedNodeStorageAllocator_t())
        : capacity_(validateCapacity(capacity)),
          idxMask_(capacity_ - 1),
          queue_(nullptr),
          headSeq_(0),
          tailSeq_(0),
          allocator_(allocator) {
        queue_ = allocator_.allocate(capacity_);
        static_assert(std::is_default_constructible_v<Type_t>,
                      "Queue element type must be default constructible");
        static_assert(std::is_trivially_destructible_v<Node_t>,
                      "Queue node destructor must be trivial");
        std::size_t constructed = 0;
        try {
            for (; constructed < capacity_; ++constructed) {
                auto& q = queue_[constructed].construct();
                q.seq_.store(constructed, std::memory_order_relaxed);
            }
        } catch (...) {
            for (std::size_t i = 0; i < constructed; ++i) {
                queue_[i].destroy();
            }
            allocator_.deallocate(queue_, capacity_);
            queue_ = nullptr;
            throw;
        }
    }

    //!
    //! @brief Destructor
    inline ~MPMCBoundedQueue() {
        if (queue_ != nullptr) {
            for (std::size_t i = 0; i < capacity_; ++i) {
                queue_[i].destroy();
            }
            allocator_.deallocate(queue_, capacity_);
            queue_ = nullptr;
        }
    }

    MPMCBoundedQueue(const MPMCBoundedQueue<Type, AlignedNodeStorageAllocator_t>&) = delete;
    MPMCBoundedQueue(MPMCBoundedQueue<Type, AlignedNodeStorageAllocator_t>&&) = delete;
    MPMCBoundedQueue<Type, AlignedNodeStorageAllocator_t>&
    operator=(const MPMCBoundedQueue<Type, AlignedNodeStorageAllocator_t>&) = delete;
    MPMCBoundedQueue<Type, AlignedNodeStorageAllocator_t>&
    operator=(MPMCBoundedQueue<Type, AlignedNodeStorageAllocator_t>&&) = delete;

    //!
    //! @brief Validate queue capacity value
    //!
    //! @param[in] capacity queue capacity (must be a power of two, at least 2)
    //!
    //! @return validated capacity
    //!
    static constexpr std::size_t validateCapacity(const std::size_t capacity) {
        if (capacity < 2) {
            throw std::runtime_error("Queue capacity must be at least 2");
        }

        if ((capacity & (capacity - 1)) != 0) {
            throw std::runtime_error("Queue capacity must be the power of 2");
        }

        constexpr std::size_t maxCapacity =
            std::size_t{1} << (std::numeric_limits<std::size_t>::digits - 2);
        if (capacity > maxCapacity) {
            throw std::runtime_error("Queue capacity is too large");
        }

        return capacity;
    }

    //!
    //! @brief Check whether queue state is internally consistent
    //!
    //! @param[in] expectedCapacity expected queue capacity
    //!
    //! @return `true` if queue storage has been initialized and matches parameters
    //!
    bool isValid(const std::size_t expectedCapacity) const noexcept {
        return queue_ != nullptr &&
               capacity_ == expectedCapacity &&
               capacity_ >= 2 &&
               (capacity_ & (capacity_ - 1)) == 0 &&
               idxMask_ == capacity_ - 1;
    }

    //!
    //! @brief Calculate storage segment length MPMC Lock-Free Queue instance takes
    //!
    //! @param[in] capacity queue capacity
    //!
    //! @return data segment size (in bytes)
    //!
    static constexpr std::size_t calculateStorageSize(const std::size_t capacity)
    {
        validateCapacity(capacity);

        const std::size_t queueHeaderSize = sizeof(MPMCBoundedQueue);
        if (capacity > std::numeric_limits<std::size_t>::max() / sizeof(AlignedNodeStorage_t)) {
            throw std::length_error("Queue storage size overflow");
        }
        const std::size_t queueBodySize = sizeof(AlignedNodeStorage_t) * capacity;
        if (queueBodySize > std::numeric_limits<std::size_t>::max() - queueHeaderSize) {
            throw std::length_error("Queue storage size overflow");
        }

        return queueHeaderSize + queueBodySize;
    }

    //!
    //! @brief Push a value into the queue
    //!
    //! @param[in] value value to be pushed into the queue
    //!
    //! @return `true` if new item has been pushed into the queue properly;
    //!         `false` if push operation could not be done; calling routine
    //!         should try it again in a while
    //!
    inline bool push(const Type_t& value) {
        //
        // headSeq_ only wraps at MAX(headSeq_) instead we use a mask to convert
        // the sequence to an array index; this is why the ring buffer must be a
        // size which is a power of 2; this also allows the sequence to double
        // as a ticket/lock
        std::size_t headSeq = headSeq_.load(std::memory_order_relaxed);

        while (true) {
            auto& node = queue_[headSeq & idxMask_].value();
            std::size_t nodeSeq = node.seq_.load(std::memory_order_acquire);

            const std::size_t dif = nodeSeq - headSeq;

            //
            // If the slot pointed by queue head has the same value as queue head
            // it means the queue is empty
            if (dif == 0) {
                //
                // Reserve a slot and move queue head;
                // if queue head isn't the same as we last checked then that means another thread beat us to the punch;
                // weak compare is faster, but can return spurious results which in this instance is OK,
                // because it is in the loop
                if (headSeq_.compare_exchange_weak(headSeq,
                                                   headSeq + 1,
                                                   std::memory_order_relaxed)) {
                    //
                    // Set the data
                    node.data_ = value;

                    //
                    // Increment slot's sequence so that the tail knows it is accessible
                    node.seq_.store(headSeq + 1,
                                    std::memory_order_release);

                    return true;
                }
            } else if (isNegativeDistance(dif)) {
                //
                // If slot's sequence is less than queue head sequence it means this slot is full and
                // therefore the buffer is full
                return false;
            } else {
                //
                // Under normal circumstances this branch should never be taken;
                // just extract current queue head sequence
                headSeq = headSeq_.load(std::memory_order_relaxed);
            }
        }

        return false;
    }

    //!
    //! @brief Pop a value from the queue
    //!
    //! @param[out] value extracted value
    //!
    //! @return `true` if an item has been exracted from the queue properly;
    //!         `false` if pop operation could not be done; calling routine
    //!         should be repeaed once again
    //!
    inline bool pop(Type_t& value) {
        std::size_t tailSeq = tailSeq_.load(std::memory_order_relaxed);

        while (true) {
            auto& node = queue_[tailSeq & idxMask_].value();
            std::size_t nodeSeq = node.seq_.load(std::memory_order_acquire);
            const std::size_t dif = nodeSeq - (tailSeq + 1);

            //
            // If sequence of the slot at queue tail is equal to the sequence of the node pointed
            // by queue head it means this slot is empty and can be used
            if (dif == 0) {
                //
                // Reserve given slot and move the tail;
                // if queue tail's sequence is not the same as we last checked then that means
                // someone beat us to the punch;
                // weak compare is faster, but can return spurious results which in this instance is OK,
                // because it in the loop
                if (tailSeq_.compare_exchange_weak(tailSeq,
                                                   tailSeq + 1,
                                                   std::memory_order_relaxed)) {
                    //
                    // Extract the data from the slot
                    value = node.data_;

                    //
                    // Set the sequence to what the head sequence should be next time around
                    node.seq_.store(tailSeq + idxMask_ + 1,
                                    std::memory_order_release);

                    return true;
                }
            } else if (isNegativeDistance(dif)) {
                //
                // If sequence of the slot at queue tail is less than expected sequence then it means
                // this slot is empty and therefore the buffer is empty
                return false;
            } else {
                //
                // Under normal circumstances this branch should never be taken
                // just extract current queue tail sequence
                tailSeq = tailSeq_.load(std::memory_order_relaxed);
            }
        }

        return false;
    }

private:
    //!
    //! Cache line,
    //! see https://nativecoding.wordpress.com/2015/06/19/multithreading-multicore-programming-and-false-sharing-benchmark
    //! to get more details about false-sharing
    //!
    using CacheLinePad_t = char[MPMC_BOUNDED_QUEUE_CACHE_LINE_SIZE];

    //!
    //! @brief Check whether modular sequence distance represents a negative value
    //!
    //! @details Sequence numbers advance monotonically and wrap modulo 2^N; queue
    //!          capacity is limited to 2^(N-2), so a negative distance always lies
    //!          in the upper half of the `size_t` range.
    //!
    //! @param[in] distance unsigned modular distance between two sequences
    //!
    //! @return `true` if distance corresponds to a negative signed difference
    //!
    static constexpr bool isNegativeDistance(const std::size_t distance) noexcept {
        return distance >= (std::size_t{1} << (std::numeric_limits<std::size_t>::digits - 1));
    }

    //!
    //! Cache Line Pad
    //!
    CacheLinePad_t pad0_;

    //!
    //! Queue capacity
    //!
    std::size_t capacity_;

    //!
    //! Index mask
    //!
    std::size_t idxMask_;

    //!
    //! Cache Line Pad
    //!
    CacheLinePad_t pad1_;

    //!
    //! Pointer to MPMC Queue body
    //!
    typename std::allocator_traits<AlignedNodeStorageAllocator_t>::pointer queue_;

    //!
    //! Cache Line Pad
    //!
    CacheLinePad_t pad2_;

    //!
    //! Index of queue head's element
    //!
    std::atomic<std::size_t> headSeq_;

    //!
    //! Cache Line Pad
    //!
    CacheLinePad_t pad3_;

    //!
    //! Index of queue tail's element
    //!
    std::atomic<std::size_t> tailSeq_;

    //!
    //! Cache Line Pad
    //!
    CacheLinePad_t pad4_;

    //!
    //! Memory allocator to prepare queue body
    //!
    AlignedNodeStorageAllocator_t allocator_;

    //!
    //! Cache Line Pad
    //!
    CacheLinePad_t pad5_;
};


}  // namespace Common
}  // namespace Defender
