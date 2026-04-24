// File		:MPMCBoundedQueue.h
// Author	:Victor Kovalevich
// Created	:Tue Oct 27 22:32:55 +03 2020
#pragma once
#include "Defender/Common/Types.h"
#include <atomic>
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
    std::byte data_[sizeof(Type)];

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
class MPMCBoundedQueue2 {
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

    MPMCBoundedQueue2() = delete;

    //!
    //! @brief Constructor (initialize new queue)
    //!
    //! @param[in] capacity queue capacity, should be the power of 2
    //! @param[in] allocator allacator used to manage queue elements
    //!
    inline MPMCBoundedQueue2(const std::size_t capacity,
                             const AlignedNodeStorageAllocator_t& allocator = AlignedNodeStorageAllocator_t())
        : capacity_(capacity),
          idxMask_(capacity - 1),
          queue_(nullptr),
          headSeq_(0),
          tailSeq_(0),
          allocator_(allocator) {
        MPMCBoundedQueue2<Type, AlignedNodeStorageAllocator_t>::checkCapacity(capacity);
        queue_ = allocator_.allocate(capacity);
        for (std::size_t i = 0; i < capacity_; i++) {
            auto& q = queue_[i].value();
            q.seq_.store(i, std::memory_order_relaxed);
        }
    }

    //!
    //! @brief Constructor (use existing queue)
    //!
    //! @details This quite strange constructor is used to get access to a
    //!          MPMCBoundedQueue2 instance already created and placed
    //!          in a (shared) memory segment; it means internal attributes
    //!          should not be initialized and created instance is just
    //!          mapped to existing one (new-in-place constructor)
    //!
    //! @param[in] allocator allocator used to manage queue elements
    //!
    inline MPMCBoundedQueue2(const AlignedNodeStorageAllocator_t& allocator)
        : allocator_(allocator) {
    }

    //!
    //! @brief Destructor
    inline ~MPMCBoundedQueue2() {
        allocator_.deallocate(queue_, capacity_);
    }

    MPMCBoundedQueue2(const MPMCBoundedQueue2<Type, AlignedNodeStorageAllocator_t>&) = delete;
    MPMCBoundedQueue2(MPMCBoundedQueue2<Type, AlignedNodeStorageAllocator_t>&&) = delete;
    MPMCBoundedQueue2<Type, AlignedNodeStorageAllocator_t>&
    operator=(const MPMCBoundedQueue2<Type, AlignedNodeStorageAllocator_t>&) = delete;
    MPMCBoundedQueue2<Type, AlignedNodeStorageAllocator_t>&
    operator=(MPMCBoundedQueue2<Type, AlignedNodeStorageAllocator_t>&&) = delete;

    //!
    //! @brief Calculate storage segment length MPMC Lock-Free Queue instance takes
    //!
    //! @tparam Queue Queue Type
    //! @param[in] capacity queue capacity
    //!
    //! @return data segment size (in byes)
    //!
    static constexpr std::size_t calculateStorageSize(const std::size_t capacity) noexcept
    {
        //
        // Queue capacity must be a power of 2 and non-zero
        assert(capacity != 0 && (capacity & (capacity - 1)) == 0);

        const std::size_t queueHeaderSize = sizeof(MPMCBoundedQueue2);
        const std::size_t queueBodySize = capacity * sizeof(AlignedNodeStorage_t);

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

            std::intptr_t dif = (std::intptr_t) nodeSeq - (std::intptr_t) headSeq;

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
            } else if (dif < 0) {
                //
                // If slot's sequence is less than queue head seqeence it means this slot is full and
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
            std::intptr_t dif = (std::intptr_t) nodeSeq - (std::intptr_t)(tailSeq + 1);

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
            } else if (dif < 0) {
                //
                // If sequence of the slot at queue tail is less than head seq then it means this slot is full
                // and therefore the buffer is full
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
    //! @brief Validate queue capacity vaue
    //!
    //! @details Throwns an exception if passed value is invalid (power of 2 is expected)
    //! @param[in] capacity value to be validated
    //!
    static void checkCapacity(const std::size_t capacity) {
        if (!capacity) {
            throw std::runtime_error("Queue capacity cannot be zero");
        }

        if (!((capacity & (~capacity + 1)) == capacity)) {
            throw std::runtime_error("Queue capacity must be the power of 2 up to 2^64 value!");
        }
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

#if 0
//!
//! @ingroup common
//!
//! @brief MPMC (Multy Producers - Multy Customers) Lock-Free Queue (#1)
//!
//! @details Orinal version is available here
//!          https://github.com/mstump/queues/blob/master/include/mpmc-bounded-queue.hpp
//!
//!          **NOTE**: please consult original code to validate synchronization
//!                    mode values not to affect queue performance characteristics
//!
//! @tparam Type data type to be managed by the queue
//! @tparam Size Queue size (should be the power of 2)
//!
template <class Type, std::size_t Size> class MPMCBoundedQueue {
public:
    //!
    //! MPMC Queue element content type
    //!
    using Type_t = Type;

    //!
    //! Max number of elements collected in the queue
    //!
    static constexpr std::size_t MaxQueueSize = Size;

    //!
    //! @brief Constructor
    //!
    inline MPMCBoundedQueue()
        : headSeq_(0),
          tailSeq_(0),
          queue_(reinterpret_cast<Node_t*>(buffer_)) {
        static_assert(Size != 0 && (~Size & 0x01) == 0x01,
                      "Size cannot be zero and must be the power of 2 up to 2^64 value!");

        for (std::size_t i = 0; i < MaxQueueSize; i++) {
            queue_[i].seq_.store(i,
                                 std::memory_order_relaxed);
        }
    }

    MPMCBoundedQueue(const MPMCBoundedQueue&) = delete;
    MPMCBoundedQueue(MPMCBoundedQueue&&) = delete;
    MPMCBoundedQueue&
    operator=(const MPMCBoundedQueue&) = delete;
    MPMCBoundedQueue&
    operator=(MPMCBoundedQueue&&) = delete;

    //!
    //! @brief Push a value into the queue
    //!
    //! @param[in] value value to be pushed into the queue
    //!
    //! @return `true` if new item has been pushed into the queue properly;
    //!         `false` if push operation could not be done; calling routine
    //!         should be repeaed once again
    //!
    inline bool push(const Type_t& value) {
        std::size_t headSeq = headSeq_.load(std::memory_order_relaxed);

        while (true) {
            Node_t& node = queue_[headSeq & IdxMask];
            std::size_t nodeSeq = node.seq_.load(std::memory_order_acquire);

            std::intptr_t dif = (std::intptr_t) nodeSeq - (std::intptr_t) headSeq;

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
            } else if (dif < 0) {
                //
                // If slot's sequence is less than queue head seqeence it means this slot is full and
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
            Node_t& node = queue_[tailSeq & IdxMask];
            std::size_t nodeSeq = node.seq_.load(std::memory_order_acquire);
            std::intptr_t dif = (std::intptr_t) nodeSeq - (std::intptr_t)(tailSeq + 1);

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
                    node.seq_.store(tailSeq + IdxMask + 1,
                                    std::memory_order_release);

                    return true;
                }
            } else if (dif < 0) {
                //
                // If sequence of the slot at queue tail is less than head seq then it means this slot is full
                // and therefore the buffer is full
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
    //! @brief Queue element (node) type
    //!
    using Node_t = struct {
        // clang-format off
        Type_t data_;                   //!< Queue element (node) content
        std::atomic<std::size_t> seq_;  //!< Queue element (node) seuence number
        // clang-format on
    };

    //!
    //! @brief Queue aligned element (node) type
    //!
    using AlignedNode_t = typename std::aligned_storage<sizeof(Node_t),
                                                        std::alignment_of<Node_t>::value>::type;

    static constexpr std::size_t IdxMask = MaxQueueSize - 1;

    //!
    //! Cache line,
    //! see https://nativecoding.wordpress.com/2015/06/19/multithreading-multicore-programming-and-false-sharing-benchmark
    //! to get more details about false-sharing
    //!
    using CacheLinePad_t = char[MPMC_BOUNDED_QUEUE_CACHE_LINE_SIZE];

    //!
    //! Cache Line Pad
    //!
    CacheLinePad_t pad0_;

    //!
    //! Queue body
    //!
    AlignedNode_t buffer_[Size];

    //!
    //! Cache Line Pad
    //!
    CacheLinePad_t pad1_;

    //!
    //! Index of queue head's element
    //!
    std::atomic<std::size_t> headSeq_;

    //!
    //! Cache Line Pad
    //!
    CacheLinePad_t pad2_;

    //!
    //! Index of queue tail's element
    //!
    std::atomic<std::size_t> tailSeq_;

    //!
    //! Cache Line Pad
    //!
    CacheLinePad_t pad3_;

    //!
    //! Poiter to queue body
    //!
    Node_t* const queue_;

    //!
    //! Cache Line Pad
    //!
    CacheLinePad_t pad4_;
};

#endif //  0

}  // namespace Common
}  // namespace Defender
