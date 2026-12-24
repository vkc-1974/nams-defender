// File		:ForkedLogBase.h
// Author	:Victor Kovalevich
// Created	:Tue Nov  3 10:52:40 +03 2020
#pragma once
#include "Defender/Common/MPMCBoundedQueue.h"
#include "Defender/Common/Impl/LoggerTraits.h"
#include "Defender/Common/Utils.h"
#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/exception/diagnostic_information.hpp>
#include <boost/asio.hpp>
#include <chrono>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <unordered_map>
#include <atomic>
#include <functional>
#include <memory>
#include <type_traits>
#include <mutex>
#include <thread>
#include <format>
#include <stdio.h>
#include <time.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdarg.h>

namespace Defender {
namespace Common {

//!
//! @ingroup forked_logger
//!
//! @brief Index Collector Unit
//!
//! @details Index Collector Unit is intended to manage indexes of shared
//!          objects; Index Collector Unit is based on MPMC ("Multy Producers -
//!          Multy Consumers") lock free queue
//!          (see @ref Defender::Common::MPMCBoundedQueue)
//!
class IndexCollector {
public:
    using Index_t = std::size_t;
    using AlignedNodeStorage_t = typename Defender::Common::AlignedMPMCBQueueNodeStraights<Index_t>::AlignedNodeStorage_t;
    using Allocator_t = boost::interprocess::allocator<AlignedNodeStorage_t,
                                                       boost::interprocess::managed_shared_memory::segment_manager>;
    using Queue_t = Defender::Common::MPMCBoundedQueue<Index_t, Allocator_t>;

    //!
    //! @brief Calculate shared memory segment size
    //!
    //! @details Given method allows to get the size of shared memory segment
    //!          to place Index Collector Unit; that allows to share Index
    //!          Collector Unit between different process/tread run-time contexts
    //!
    //! @param[in] capacity queue capacity
    //!
    //! @return shared memory segment size (in bytes) to place Index Collector
    //!         Unit for passed `capacity` value
    //!
    static std::size_t getSharedMemorySegmentSize(const std::size_t capacity) {
        Queue_t::validateCapacity(capacity);
        if (capacity > std::numeric_limits<std::size_t>::max() / sizeof(AlignedNodeStorage_t)) {
            throw std::length_error("Index collector segment size overflow");
        }
        const std::size_t bodySize = sizeof(AlignedNodeStorage_t) * capacity;
        if (bodySize > std::numeric_limits<std::size_t>::max() - sizeof(IndexCollector)) {
            throw std::length_error("Index collector segment size overflow");
        }
        return sizeof(IndexCollector) + bodySize;
    }

    //!
    //! @brief Constructor
    //!
    //! @details This constructor is intended to be used on "Message Producer" side
    //!
    //! @param[in] capacity MPMC queue capacity
    //! @param[in] allocator allocator to get a memory segment for MPMC queue; usually
    //!                      shared memory segment allocator is used
    //!
    inline IndexCollector(const std::size_t capacity, const Allocator_t& allocator)
        : queue_(capacity, allocator) {
    }

    //!
    //! @brief Check whether collector queue storage is consistent
    //!
    //! @param[in] expectedCapacity expected queue capacity
    //!
    //! @return `true` if collector queue is initialized and matches expected capacity
    //!
    bool isValid(const std::size_t expectedCapacity) const noexcept {
        return queue_.isValid(expectedCapacity);
    }

    IndexCollector() = delete;
    IndexCollector(const IndexCollector&) = delete;
    IndexCollector(IndexCollector&&) = delete;
    IndexCollector& operator=(const IndexCollector&) = delete;
    IndexCollector& operator=(IndexCollector&&) = delete;

    //!
    //! @brief Push an index into the queue
    //!
    //! @param[in] value index value to be pushed into the queue
    //!
    //! @return `true` if passed value has been pushed successfully;
    //!         `false` if the operation has failed (it means calling routine
    //!         should repeat it again itself)
    inline bool push(const Index_t value) {
        return queue_.push(value);
    }

    //!
    //! @brief Pop an index from the queue
    //!
    //! @param[out] value extracted index value
    //!
    //! @return `true` if a value has been extracted successfully;
    //!         `false` if the operation has failed (it means calling routine
    //!         should repeat it again itself)
    inline bool pop(Index_t& value) {
        return queue_.pop(value);
    }

protected:
    //!
    //! @brief MPMC lock free queue to callect indexes
    //!
    Queue_t queue_;
};

//!
//! @ingroup forked_logger
//!
//! @brief Timestamp Representer
//!
//! @details Abstact class declaring an interface how to represent a timestamp in
//!          a human readable format
class ITimestampRepresentationUnit {
public:
    virtual ~ITimestampRepresentationUnit() = default;

    //!
    //! @brief Convert a timestamp into a string in human readable format
    //!
    //! @param[in] timestamp timestamp value to be processed
    //!
    //! @return timestamp in human readable format
    //!
    virtual std::string operator()(const struct timespec& timestamp) = 0;
};

using ITimestampRepresentationUnitSPtr_t = std::shared_ptr<ITimestampRepresentationUnit>;

//!
//!
//! @ingroup forked_logger
//!
//! @brief Timestamp Representer abstract builder
//!
//! @param[in] options logger options
//!
//! @return Concrete Timestamp Representer according to parameters from passed
//!         `options`
//!
ITimestampRepresentationUnitSPtr_t buildTimestampRepresentationUnit(const Defender::Common::LogOptions& options);

constexpr Defender::Common::tid_t TIDUnknown = -1;

//!
//! @ingroup forked_logger
//!
//! @brief Base class implementing base message manipulate routines
//!
//! @tparam MessageLength max length o a message
//!
template <std::size_t MessageLength> class MessagePipeBase {
public:
    //!
    //! @typedef Message_t
    //! @brief Message body buffer
    //!
    using Message_t = std::array<char, MessageLength>;

    //!
    //! @typedef CheckAttemptStateFunc_t
    //! @brief A routine used to check if another attempt can be done or not
    //!
    using CheckAttemptStateFunc_t = std::function<bool(const std::size_t)>;

    //!
    //! @brief Max length of a message
    //!
    static constexpr std::size_t MaxMessageLength = MessageLength;

protected:
    //!
    //! @brief Message container
    //!
    struct MessageBody {
        //!
        //! @brief Message index
        //!
        std::size_t msgIdx_ = 0;

        //!
        //! @brief Message log priority
        //!
        Defender::Common::LogPriority logPriority_ = Defender::Common::LogPriority::Emerg;

        //!
        //! @brief Message timestamp
        //!
        struct timespec timestamp_ = {};

        //!
        //! @brief Message thread source
        //!
        Defender::Common::tid_t tid_ = TIDUnknown;

        //!
        //! @brief Message content
        //!
        Message_t message_ = {};
    };

    using MessageBody_t = struct MessageBody;
    using AlignedMessageBodyStorage_t = Defender::Common::AlignedStorage<MessageBody_t>;
    using AlignedMessageBodyStorageAllocator_t = boost::interprocess::allocator<AlignedMessageBodyStorage_t,
                                                                                boost::interprocess::managed_shared_memory::segment_manager>;
    //!
    //! @brief Shared Memory Segment class
    //!
    //! @details Shared Memory Segment data structure presents a process/thread
    //!          shared segment used by Message Providers (publish log messages)
    //!          and Message Consumer (collects posted log messages and flushes
    //!          them to a file/stream).
    //!
    //!          Slot lifecycle contract: every message index is in exactly one
    //!          state at a time:
    //!          * in @ref freeBufferIndexCollector_ (free);
    //!          * reserved by a producer thread (in-flight);
    //!          * in @ref populatedBufferIndexCollector_ (published);
    //!          * held by the consumer while flushing (in-flight).
    //!          The sum of slots in all states equals @ref capacity_.
    //!          If a producer fails to publish a reserved message it returns
    //!          the slot to the free queue; if a slot cannot be returned or
    //!          released, @ref segmentError_ is set and the logger degrades
    //!          to silent mode until the application restarts.
    //!          A producer crash between reserve and publish loses at most one
    //!          slot per producer thread; a consumer crash between get and
    //!          release loses at most one slot plus already extracted but not
    //!          yet flushed messages. In-flight slots are not recovered.
    //!
    class SharedMemorySegment {
    public:
        //!
        //! @brief Calculate shared memory segment size
        //!
        //! @details Given method allows to get the size of Shared Memory Segment
        //!          instance tp allocate proper interprocess shared memory
        //!
        //! @param[in] capacity queue capacity
        //!
        //! @return shared memory segment size (in bytes)
        //!
        static constexpr std::size_t getSharedMemorySegmentSize(const std::size_t capacity) {
            IndexCollector::Queue_t::validateCapacity(capacity);

            // Segment manager header plus per-allocation bookkeeping/alignment
            // for SharedMemorySegment itself, two index queues and msgBuffers.
            constexpr std::size_t segmentManagerOverhead =
                sizeof(boost::interprocess::managed_shared_memory::segment_manager) +
                16 * alignof(std::max_align_t);

            const std::size_t nodeBodiesSize = checkedMul(sizeof(typename IndexCollector::AlignedNodeStorage_t), capacity);
            const std::size_t queueBodiesSize = checkedAdd(nodeBodiesSize, nodeBodiesSize);
            const std::size_t messageBodiesSize = checkedMul(sizeof(AlignedMessageBodyStorage_t), capacity);

            return checkedAdd(sizeof(SharedMemorySegment),
                              checkedAdd(queueBodiesSize,
                                         checkedAdd(messageBodiesSize, segmentManagerOverhead)));
        }

        static constexpr std::uint64_t SegmentMagic = 0x4E414D5344454655ULL;
        static constexpr std::uint32_t SegmentLayoutVersion = 2;

        SharedMemorySegment() = delete;
        SharedMemorySegment(const SharedMemorySegment&) = delete;
        SharedMemorySegment(SharedMemorySegment&&) = delete;

        //!
        //! @brief Constructor
        //!
        //! @details This constructor is intended to be used on "Message Producer" side
        //!
        //! @param[in] capacity queue capacity
        //! @param[in] allocator memory allocator to be used for memory
        //!                      allocation purposes (usually shared memory
        //!                      segment allocator is used)
        //!
        SharedMemorySegment(const std::size_t capacity, const AlignedMessageBodyStorageAllocator_t& allocator)
            : magic_(SegmentMagic),
              layoutVersion_(SegmentLayoutVersion),
              messageLength_(MessageLength),
              messageBodySize_(sizeof(MessageBody_t)),
              queueNodeStorageSize_(sizeof(typename IndexCollector::AlignedNodeStorage_t)),
              capacity_(IndexCollector::Queue_t::validateCapacity(capacity)),
              freeBufferIndexCollector_(capacity_, allocator),
              populatedBufferIndexCollector_(capacity_, allocator),
              allocator_(allocator) {
            msgBuffers_ = allocator_.allocate(capacity_);
            std::size_t constructed = 0;
            try {
                for (; constructed < capacity_; ++constructed) {
                    auto& msg = msgBuffers_[constructed].construct();
                    msg.msgIdx_ = constructed;
                }
            } catch (...) {
                for (std::size_t idx = 0; idx < constructed; ++idx) {
                    msgBuffers_[idx].destroy();
                }
                allocator_.deallocate(msgBuffers_, capacity_);
                msgBuffers_ = nullptr;
                throw;
            }
        }

        ~SharedMemorySegment() {
            if (msgBuffers_ != nullptr) {
                for (std::size_t idx = 0; idx < capacity_; ++idx) {
                    msgBuffers_[idx].destroy();
                }
                allocator_.deallocate(msgBuffers_, capacity_);
                msgBuffers_ = nullptr;
            }
        }

        //!
        //! @brief Validate shared segment layout and internal state
        //!
        //! @return `true` if segment was created for the same MessageLength and
        //!         contains consistent queue/message storages
        //!
        bool isValid() const noexcept {
            return magic_ == SegmentMagic &&
                   layoutVersion_ == SegmentLayoutVersion &&
                   messageLength_ == MessageLength &&
                   messageBodySize_ == sizeof(MessageBody_t) &&
                   queueNodeStorageSize_ == sizeof(typename IndexCollector::AlignedNodeStorage_t) &&
                   capacity_ >= 2 &&
                   (capacity_ & (capacity_ - 1)) == 0 &&
                   msgBuffers_ != nullptr &&
                   freeBufferIndexCollector_.isValid(capacity_) &&
                   populatedBufferIndexCollector_.isValid(capacity_);
        }

        //!
        //! @brief Reset (initialize) internal buffers to collect published
        //!        messages
        //!
        inline void resetBufferIndexes() {
            if (msgBuffers_ == nullptr) {
                throw std::runtime_error("Message buffers are not initialized");
            }
            for (std::size_t idx = 0; idx < capacity_; idx++) {
                msgBuffers_[idx].value().msgIdx_ = idx;
            }
        }

        //!
        //! @brief Reset PID (process id) of Message Producer side
        //!
        //! @param[in] pid new process id value
        //!
        void resetProducer(const pid_t pid = -1) {
            producerPId_.store(pid, std::memory_order_release);
        }

        //!
        //! @brief Get PID (process id) of Message Producer side
        //!
        //! @return PID (process id) of Message Producer side
        //!
        pid_t getProducer() const {
            return producerPId_.load(std::memory_order_consume);
        }

        //!
        //! @brief Reset PID (process id) of Message Consumer side
        //!
        //! @param[in] pid new process id value
        //!
        void resetConsumer(const pid_t pid = -1) {
            consumerPId_.store(pid, std::memory_order_release);
        }

        //!
        //! @brief Get PID (process id) of Message Consumer side
        //!
        //! @return PID (process id) of Message Consumer side
        //!
        pid_t getConsumer() const {
            return consumerPId_.load(std::memory_order_consume);
        }

        //!
        //! @brief Record dropped messages count
        //!
        //! @param[in] count number of lost/dropped messages to add
        //!
        inline void addDroppedMessage(const std::uint64_t count = 1) noexcept {
            droppedMessages_.fetch_add(count, std::memory_order_relaxed);
        }

        //!
        //! @brief Get total number of dropped messages
        //!
        //! @return number of messages lost due to reserve/publish/release
        //!         failures
        //!
        inline std::uint64_t getDroppedMessages() const noexcept {
            return droppedMessages_.load(std::memory_order_relaxed);
        }

        //!
        //! @brief Mark segment as broken (slot lifecycle invariant violated)
        //!
        inline void markSegmentError() noexcept {
            segmentError_.store(true, std::memory_order_release);
        }

        //!
        //! @brief Check if segment has been marked as broken
        //!
        //! @return `true` if slot lifecycle invariant has been violated
        //!
        inline bool hasSegmentError() const noexcept {
            return segmentError_.load(std::memory_order_acquire);
        }

        //!
        //! Shared memory layout cookie
        //!
        std::uint64_t magic_ = SegmentMagic;
        std::uint32_t layoutVersion_ = SegmentLayoutVersion;
        std::size_t messageLength_ = 0;
        std::size_t messageBodySize_ = 0;
        std::size_t queueNodeStorageSize_ = 0;

        //!
        //! MPMC queue capacity
        //!
        std::size_t capacity_ = {};

        //!
        //! Indexes of free message buffers; when a message is published Forked
        //! Logger engine gets a message index (and reserves appropriate message
        //! buffer) from given collector and put it back once message flushing
        //! is over
        //!
        IndexCollector freeBufferIndexCollector_ = {};

        //!
        //! Indexes of populated message buffers (Message Producer gets a free
        //! message body index (see @ref freeBufferIndexCollector_), populates
        //! appropriate message body (reffered by message index) and put this
        //! index into `populatedBufferIndexCollector_`; in the turn Message
        //! Consumer extracs posted messages' indexes from
        //! `populatedBufferIndexCollector_`, flushes appropriate messages and
        //! puts message indexes back to @ref freeBufferIndexCollector_; message
        //! index process cycle is completed
        //!
        IndexCollector populatedBufferIndexCollector_ = {};

        //!
        //! Message Producer PID (process id)
        //!
        mutable std::atomic<pid_t> producerPId_ = -1;

        //!
        //! Message Consumer PID (process id)
        //!
        mutable std::atomic<pid_t> consumerPId_ = -1;

        //!
        //! Number of messages dropped due to reserve/publish/release failures
        //!
        mutable std::atomic<std::uint64_t> droppedMessages_ = 0;

        //!
        //! Flag set when slot lifecycle invariant is violated and the segment
        //! can no longer be used safely
        //!
        mutable std::atomic<bool> segmentError_ = false;

        //!
        //! Array of message buffers where published diagnostic messages
        //! are put into (allocated by using of @ref allocator_ allocator
        //!
        typename AlignedMessageBodyStorageAllocator_t::pointer msgBuffers_ = {};

    private:
        static constexpr std::size_t checkedAdd(const std::size_t lhs, const std::size_t rhs) {
            if (lhs > std::numeric_limits<std::size_t>::max() - rhs) {
                throw std::length_error("Shared memory segment size overflow");
            }
            return lhs + rhs;
        }

        static constexpr std::size_t checkedMul(const std::size_t lhs, const std::size_t rhs) {
            if (lhs != 0 && rhs > std::numeric_limits<std::size_t>::max() / lhs) {
                throw std::length_error("Shared memory segment size overflow");
            }
            return lhs * rhs;
        }

        static_assert(std::atomic<pid_t>::is_always_lock_free,
                      "std::atomic<pid_t> must be always lock-free for interprocess use");
        static_assert(std::atomic<std::uint64_t>::is_always_lock_free,
                      "std::atomic<std::uint64_t> must be always lock-free for interprocess use");
        static_assert(std::atomic<bool>::is_always_lock_free,
                      "std::atomic<bool> must be always lock-free for interprocess use");

        //!
        //! Memory allocator to prepare @ref msgBuffers_
        //! **NOTE:** SharedMemorySegment instance should be allocated
        //!           by using of the same memory allocator so that
        //!           all components are placed within the same interpocess
        //!           shared memory segment instance
        //!
        AlignedMessageBodyStorageAllocator_t allocator_ = {};
    };

    using SharedMemorySegment_t = struct SharedMemorySegment;
    using Index_t = typename IndexCollector::Index_t;

    static constexpr std::string_view SharedMemorySegmentName = "MessagePipeSharedSegment";

    //!
    //! @brief Constructor (used on Message Producer side)
    //!
    //! Creates shared memory segment used to publish diagnostic messages
    //!
    //! @param[in] logOptions loger options
    //! @param[in] name system wide interprocess shared memory segment
    //!                 to be created
    //! @param[in] capacity message queue capacity
    //! @param[in] perm interprocess shared memory segment access permissions
    //!
    MessagePipeBase(const Defender::Common::LogOptions& logOptions,
                    const std::string& name,
                    const std::size_t capacity,
                    const boost::interprocess::permissions& perm = boost::interprocess::permissions())
        : options_(logOptions),
          segmentName_(name),
          segment_(boost::interprocess::create_only,
                   name.c_str(),
                   getSharedMemorySegmentSize(capacity),
                   nullptr,
                   perm),
          segmentData_(nullptr) {
        try {
            segmentData_ = segment_.construct<SharedMemorySegment_t>(SharedMemorySegmentName.data())(capacity,
                                                                                                    AlignedMessageBodyStorageAllocator_t(segment_.get_segment_manager()));
            if (segmentData_ == nullptr || !segmentData_->isValid()) {
                throw std::runtime_error(std::format("Unable to initialize shared memory segment [{}]", name));
            }
            initFreeBufferIndexCollector(capacity);
        } catch (...) {
            if (segmentData_ != nullptr) {
                segment_.destroy<SharedMemorySegment_t>(SharedMemorySegmentName.data());
                segmentData_ = nullptr;
            }
            if (!segmentName_.empty()) {
                boost::interprocess::shared_memory_object::remove(segmentName_.c_str());
            }
            throw;
        }
    }

    //!
    //! @brief Constructor (used on Message Consumer side)
    //!
    //! Opens existing memory segment used to get published messages
    //!
    //! @param[in] logOptions logger options
    //! @param[in] name system wide interprocess shared memory segment
    //!
    MessagePipeBase(const Defender::Common::LogOptions& logOptions,
                    const std::string& name)
        : options_(logOptions),
          segmentName_(name),
          segment_(boost::interprocess::open_only,
                   name.c_str()),
          segmentData_(nullptr) {
        auto found = segment_.find<SharedMemorySegment_t>(SharedMemorySegmentName.data());
        if (found.first == nullptr || found.second != 1) {
            throw std::runtime_error(std::format("Shared memory segment [{}] does not contain single [{}]",
                                                 name,
                                                 SharedMemorySegmentName));
        }
        if (!found.first->isValid()) {
            throw std::runtime_error(std::format("Shared memory segment [{}] has incompatible layout or corrupted state",
                                                 name));
        }
        segmentData_ = found.first;
    }

    virtual ~MessagePipeBase() = default;

    //!
    //! @brief This method removes shared memory segment instance used for
    //!        interprocess communications
    //!
    //!
    void cleanUpShMemSegment() {
        if (segmentName_.empty()) {
            return;
        }
        if (!boost::interprocess::shared_memory_object::remove(segmentName_.c_str())) {
#ifdef FORKED_LOG_INTERNAL_PRINT
            fprintf(stderr,
                    "Unable to remove shared memory segment [%s]\n",
                    segmentName_.c_str());
#endif // FORKED_LOG_INTERNAL_PRINT
        }
    }

    //!
    //! @brief Initialize Index Collector unit with free (ready to be populated)
    //!        message buffers' indexes
    //!
    //! @param[in] capacity MPMC queue capacity
    //!
    void
    initFreeBufferIndexCollector(const std::size_t capacity) {
        if (segmentData_ == nullptr) {
            throw std::runtime_error("Shared memory segment is not initialized");
        }
        segmentData_->resetBufferIndexes();

        for (Index_t idx = 0; idx < capacity; idx++) {
            if (!segmentData_->freeBufferIndexCollector_.push(idx)) {
                throw std::runtime_error("Unable to initialize free buffer index queue");
            }
        }
    }

    //!
    //! @brief Validate message buffer index against segment capacity
    //!
    //! @param[in] idx message buffer index
    //!
    //! @return `true` if index addresses existing message buffer
    //!
    bool isValidMessageIndex(const Index_t idx) const noexcept {
        return segmentData_ != nullptr && idx < segmentData_->capacity_;
    }

    //!
    //! @brief Calculate shared memory segment size
    //!
    //! @param[in] capacity MPMC queue capacity
    //!
    //! @return shared memory segment size
    static std::size_t
    getSharedMemorySegmentSize(const std::size_t capacity) {
#ifdef FORKED_LOG_INTERNAL_PRINT
        fprintf(stderr,
                "SharedMemorySegment_t::getSharedMemorySegmentSize(capacity): %lu\n",
                SharedMemorySegment_t::getSharedMemorySegmentSize(capacity));
#endif //  FORKED_LOG_INTERNAL_PRINT
        return SharedMemorySegment_t::getSharedMemorySegmentSize(capacity);
    }

    //!
    //! Logger options
    //!
    Defender::Common::LogOptions options_;

    //!
    //! System wide name of shared memory segment (examine /dev/shmem directory
    //! to get known if a shared memory segment with given name exists)
    //!
    std::string segmentName_;

    //!
    //! Shared Memory Segment unit
    //!
    boost::interprocess::managed_shared_memory segment_;

    //!
    //! Pointer to the @ref SharedMemorySegment_t instance placed within
    //! @ref segment_
    //!
    SharedMemorySegment_t* segmentData_;
};

//!
//! @ingroup forked_logger
//!
//! @brief Message Pipe Producer
//!
//! @tparam MessageLength MPMC queue capacity
//!
template <std::size_t MessageLength> class ForkedMessagePipeProducer: public MessagePipeBase<MessageLength> {
public:
    //!
    //! @brief Max length of a message
    //!
    static constexpr std::size_t MaxMessageLength = MessageLength;

protected:
    using MessagePipeBase_t = MessagePipeBase<MessageLength>;
    using MessageBody_t = typename MessagePipeBase_t::MessageBody_t;
    using Index_t = typename MessagePipeBase_t::Index_t;
    using CheckAttemptStateFunc_t = typename MessagePipeBase_t::CheckAttemptStateFunc_t;

    //!
    //! @brief Constructor
    //!
    //! @param[in] logOptions logger options
    //! @param[in] name of system wide interprocess shared memory segment
    //!                 to be created
    //! @param[in] capacity message queue capacity
    //! @param[in] perm interprocess shared memory segment access permissions
    //!
    ForkedMessagePipeProducer(const Defender::Common::LogOptions& logOptions,
                              const std::string& name,
                              const std::size_t capacity,
                              const boost::interprocess::permissions& perm = boost::interprocess::permissions())
        : MessagePipeBase_t(logOptions,
                            name,
                            capacity,
                            perm) {
    }

    virtual ~ForkedMessagePipeProducer() override = default;

    //!
    //! @brief Reserve a message body (to be populated by posted message)
    //!
    //! @param[out] msg reserved message body instance
    //! @param[in] block boolean flag saying if blocked (`true`) or not-blocking
    //!                  (`false`) mode is used
    //!
    //! @return `true` if operation has completed successfully or `false` if
    //!         operation has failed (calling routine should re-try to reserve
    //!         another message body instance itself)
    //!
    bool reserveMessage(MessageBody_t*& msg,
                        const bool block = false) {
        assert(this->segmentData_ != nullptr);

        Index_t idx;

        do {
            if (this->segmentData_->freeBufferIndexCollector_.pop(idx)) {
                if (!this->isValidMessageIndex(idx)) {
                    throw std::runtime_error("Free buffer index is out of segment capacity");
                }
                assert(this->segmentData_->msgBuffers_[idx].value().msgIdx_ == idx);
                msg = &this->segmentData_->msgBuffers_[idx].value();

                return true;
            }
        } while (block);

        return false;
    }

    //!
    //! @brief Reserve a message body (to be populated by posted message)
    //!
    //! @param[out] msg reserved message body instance
    //! @param[in] func validation functor called to get known if another
    //!                 attempt to reserve a message body instance can be done
    //!                 (it returns `true` to go on or `false` to stop trying)
    //! @return `true` if operation has completed successfully or `false` if
    //!         operation has failed (calling routine should re-try to reserve
    //!         another message body instance itself)
    //!
    bool reserveMessage(MessageBody_t*& msg,
                        const CheckAttemptStateFunc_t& func) {
        assert(this->segmentData_ != nullptr);
        Index_t idx;
        std::size_t attemptCount = 0;
        while (func(attemptCount)) {
            if (this->segmentData_->freeBufferIndexCollector_.pop(idx)) {
                if (!this->isValidMessageIndex(idx)) {
                    throw std::runtime_error("Free buffer index is out of segment capacity");
                }
                auto& msgBody = this->segmentData_->msgBuffers_[idx].value();
#ifdef FORKED_LOG_INTERNAL_PRINT
                if (msgBody.msgIdx_!=idx) {
                    fprintf(stderr,
                            "[%s][Error]: segmentData_->msgBuffers_[%lu].msgIdx_==[%lu]\n",
                            __FUNCTION__,
                            idx,
                            msgBody.msgIdx_);
                }
#endif //  FORKED_LOG_INTERNAL_PRINT
                assert(msgBody.msgIdx_ == idx);
                msg = &msgBody;
                return true;
            }
            attemptCount++;
        }
        return false;
    }

    //!
    //! @brief Push (publish) a populated message
    //!
    //! @param[in] msg reserved message body instance
    //! @param[in] block boolean flag saying if blocked (`true`) or not-blocking
    //!                  (`false`) mode is used
    //!
    //! @return `true` if operation has completed successfully or `false` if
    //!         operation has failed (calling routine should re-try to reserve
    //!         another message body instance itself)
    //!
    bool pushMessage(const MessageBody_t& msg,
                     const bool block = false) {
        assert(this->segmentData_ != nullptr);
        assert(this->segmentData_->capacity_ > msg.msgIdx_);

        do {
            if (this->segmentData_->populatedBufferIndexCollector_.push(msg.msgIdx_)) {
                return true;
            }
        } while (block);

        return false;
    }

    //!
    //! @brief Push (publish) a populated message
    //!
    //! @param[in] msg reserved message body instance
    //! @param[in] func valiation functor called to get known if another attempt
    //!                 to reserve a message body instance should be done (it
    //!                 returns `true` to go on or `false` to stop trying)
    //! @return `true` if operation has completed successfully or `false` if
    //!         operation has failed (calling routine should re-try to reserve
    //!         another message body instance itself)
    //!
    bool pushMessage(const MessageBody_t& msg,
                     const CheckAttemptStateFunc_t& func) {
        assert(this->segmentData_ != nullptr);
        assert(this->segmentData_->capacity_ > msg.msgIdx_);
        std::size_t attemtCount = 0;
#ifdef FORKED_LOG_INTERNAL_PRINT
        fprintf(stderr,
                "%s: %d\n",
                __FUNCTION__,
                msg.tid_);
#endif //  FORKED_LOG_INTERNAL_PRINT
        while (func(attemtCount)) {
            if (this->segmentData_->populatedBufferIndexCollector_.push(msg.msgIdx_)) {
                return true;
            }
            attemtCount++;
        }
        return false;
    }

    //!
    //! @brief Return a reserved message slot back to the free queue
    //!
    //! @details Called when a reserved message cannot be published (publish
    //!          attempt failed or an exception interrupted message
    //!          formatting). Keeps the slot lifecycle invariant. If the slot
    //!          cannot be returned, the segment is marked as broken.
    //!
    //! @param[in] msg reserved message body instance
    //! @return `true` if the slot has been returned successfully
    //!
    bool returnReservedMessage(const MessageBody_t& msg) {
        assert(this->segmentData_ != nullptr);
        assert(msg.msgIdx_ < this->segmentData_->capacity_);
        if (this->segmentData_->freeBufferIndexCollector_.push(msg.msgIdx_)) {
            return true;
        }
        this->segmentData_->markSegmentError();
        return false;
    }
};

//!
//! @ingroup forked_logger
//!
//! @brief Message Pipe Consumer
//!
//! @tparam MessageLength MPMC queue capacity
//!
template <std::size_t MessageLength> class ForkedMessagePipeConsumer: public MessagePipeBase<MessageLength> {
public:
    using MessagePipeBase_t = MessagePipeBase<MessageLength>;
    using MessageBody_t = typename MessagePipeBase_t::MessageBody_t;
    using Message_t = typename MessagePipeBase_t::Message_t;
    using Index_t = typename MessagePipeBase_t::Index_t;
    using CheckAttemptStateFunc_t = typename MessagePipeBase_t::CheckAttemptStateFunc_t;

    //!
    //! @brief Max length of a message
    //!
    static constexpr std::size_t MaxMessageLength = MessageLength;

    //!
    //! @brief Constructor
    //!
    //! @param[in] logOptions logger options
    //! @param[in] name of system wide interprocess shared memory segment
    //!                 to be opened
    ForkedMessagePipeConsumer(const Defender::Common::LogOptions& logOptions,
                              const std::string& name) try
        : MessagePipeBase_t(logOptions, name) {
    } catch (const std::exception& excp) {
        fprintf(stderr,
                "%s[%d]: STD exception: [%s]\n",
                __FUNCTION__,
                getpid(),
                excp.what());
        throw;
    } catch (const boost::exception& excp) {
        fprintf(stderr,
                "%s[%d]: BOOST exception: [%s]\n",
                __FUNCTION__,
                getpid(),
                boost::diagnostic_information(excp).c_str());
        throw;
    } catch (...) {
        fprintf(stderr,
                "%s[%d]: Unknown/unsupported exception\n",
                __FUNCTION__,
                getpid());
        throw;
    }

    virtual ~ForkedMessagePipeConsumer() override = default;

    //!
    //! @brief Get a posted message
    //!
    //! @details Discussed message is reserved and posted by using of following
    //!          routines:
    //!          * @ref ForkedMessagePipeProducer::reserveMessage
    //!          * @ref ForkedMessagePipeProducer::pushMessage
    //!
    //! @param[out] msg extracted from interprocess queue  message body instance
    //! @param[in] block boolean flag saying if blocked (`true`) or not-blocking
    //!                  (`false`) mode is used
    //! @return `true` if operation has completed successfully or `false` if
    //!         operation has failed (calling routine should re-try to reserve
    //!         another message body instance itself)
    //!
    bool getMessage(MessageBody_t*& msg,
                    const bool block = false) {
        assert(this->segmentData_ != nullptr);

        Index_t idx;

        do {
            if (this->segmentData_->populatedBufferIndexCollector_.pop(idx)) {
                if (!this->isValidMessageIndex(idx)) {
                    throw std::runtime_error("Populated buffer index is out of segment capacity");
                }
                auto& msgBody = this->segmentData_->msgBuffers_[idx].value();
                assert(msgBody.msgIdx_ == idx);
                msg = &msgBody;
                return true;
            }
        } while (block);

        return false;
    }

    //!
    //! @brief Get a posted message
    //!
    //! @details Discussed message is reserved and posted by using of following
    //!          routines:
    //!          * @ref ForkedMessagePipeProducer::reserveMessage
    //!          * @ref ForkedMessagePipeProducer::pushMessage
    //!
    //! @param[out] msg extracted from interprocess queue  message body instance
    //! @param[in] func validation functor called to get known if another
    //!                 attempt to extract a message body instance can be done
    //!                 (it returns `true` to go on or `false` to stop trying)
    //! @return `true` if operation has completed successfully or `false` if
    //!         operation has failed (calling routine should re-try to reserve
    //!         another message body instance itself)
    //!
    bool getMessage(MessageBody_t*& msg,
                    const CheckAttemptStateFunc_t& func) {
        assert(this->segmentData_ != nullptr);
        Index_t idx;
        std::size_t attemptCount = 0;
        while (func(attemptCount)) {
            if (this->segmentData_->populatedBufferIndexCollector_.pop(idx)) {
                if (!this->isValidMessageIndex(idx)) {
                    throw std::runtime_error("Populated buffer index is out of segment capacity");
                }
                auto& msgBody = this->segmentData_->msgBuffers_[idx].value();
                assert(msgBody.msgIdx_ == idx);
                msg = &msgBody;
                return true;
            }
            attemptCount++;
        }
        return false;
    }

    //!
    //! @brief Release a message (usually after message content flushing is over)
    //!
    //! @param[in] msg message body instance to be released
    //! @param[in] block boolean flag saying if blocked (`true`) or not-blocking
    //!                  (`false`) mode is used
    //!
    //! @return `true` if operation has completed successfully or `false` if
    //!         operation has failed (calling routine should re-try to reserve
    //!         another message body instance itself)
    //!
    bool releaseMessage(const MessageBody_t& msg,
                        const bool block = false) {
        assert(this->segmentData_ != nullptr);
        assert(this->segmentData_->capacity_ > msg.msgIdx_);

        do {
            if (this->segmentData_->freeBufferIndexCollector_.push(msg.msgIdx_)) {
                return true;
            }
        } while (block);

        return false;
    }

    //!
    //! @brief Release a message (usually after message content flushing is over)
    //!
    //! @param[in] msg message body instance to be released
    //! @param[in] func validation functor called to get known if another
    //!                 attempt to release a message body instance can be done
    //!                 (it returns `true` to go on or `false` to stop trying)
    //!
    //! @return `true` if operation has completed successfully or `false` if
    //!         operation has failed (calling routine should re-try to reserve
    //!         another message body instance itself)
    //!
    bool releaseMessage(const MessageBody_t& msg,
                        const CheckAttemptStateFunc_t& func) {
        assert(this->segmentData_ != nullptr);
        assert(this->segmentData_->capacity_ > msg.msgIdx_);
        std::size_t attemptCount = 0;
        while (func(attemptCount)) {
            if (this->segmentData_->freeBufferIndexCollector_.push(msg.msgIdx_)) {
                return true;
            }
            attemptCount++;
        }
        return false;
    }

    //!
    //! @brief Release a message and record failure if release has failed
    //!
    //! @details If the slot cannot be returned to the free queue, increments
    //!          dropped messages counter and marks the segment as broken.
    //!
    //! @param[in] msg message body instance to be released
    //! @return `true` if the slot has been released successfully
    //!
    bool releaseMessageChecked(const MessageBody_t& msg) {
        assert(this->segmentData_ != nullptr);
        if (this->releaseMessage(msg, false)) {
            return true;
        }
        this->segmentData_->addDroppedMessage();
        this->segmentData_->markSegmentError();
        return false;
    }
};

//!
//! @ingroup forked_logger
//!
//! @brief Forked Logger Message Consumer
//!
//! @tparam MessageLength MPMC queue capacity
//!
template <std::size_t MessageLength> class ForkedLoggerMessageConsumer: public ForkedMessagePipeConsumer<MessageLength> {
public:
    using ForkedMessagePipeConsumer_t = ForkedMessagePipeConsumer<MessageLength>;
    using Message_t = typename ForkedMessagePipeConsumer_t::Message_t;
    using MessageBody_t = typename ForkedMessagePipeConsumer_t::MessageBody_t;

    //!
    //! @brief Max length of a message
    //!
    static constexpr std::size_t MaxMessageLength = MessageLength;

    //!
    //! @brief Default number of idle cycles (no messages posted) after forcing
    //!        flush is done (useful for file destination mode)
    //!
    static constexpr std::size_t DefaultIdlePeriod = 16;

    virtual ~ForkedLoggerMessageConsumer() override = default;

    //!
    //! @brief Start running flushing procedure
    //!
    //! @details Flushing procedure is a periodic activated process that extracts
    //!          posted messages and flushes them
    void run() {
        flushTimer_.expires_after(flushPeriod_);
        flushTimer_.async_wait([this](const boost::system::error_code& ec) {
            flushTimerHandler(ec);
        });
        signal_.async_wait([this](const boost::system::error_code& ec,
                                  const int signalNumber) {
            stopSignalHandler(ec, signalNumber);
        });
        auto task = [this]() {
            flushTimerHandlerAction();
        };
        boost::asio::post(ioService_,
                          std::move(task));
    }

protected:
    //!
    //! @brief Constructor
    //!
    //! @param[in] ioService ASIO context instance
    //! @param[in] logTraits logger options
    //! @param[in] forkedLogTraits Forked Logger specific options
    //! @param[in] timestampRepresentationUnit Timestamp Representation Unit
    //!
    ForkedLoggerMessageConsumer(boost::asio::io_context& ioService,
                                const Defender::Common::LogTraits& logTraits,
                                const Defender::Common::ForkedLogTraits& forkedLogTraits,
                                const ITimestampRepresentationUnitSPtr_t timestampRepresentationUnit) try
        : ForkedMessagePipeConsumer_t(logTraits.options_,
                                      forkedLogTraits.sharedMemorySegmentName_),
          ioService_(ioService),
          logSource_(logTraits.logSource_),
          hostName_(forkedLogTraits.hostName_),
          flushTimer_(ioService),
          signal_(ioService),
          flushPeriod_(forkedLogTraits.flushPeriod_),
          timestampRepresentationUnit_(timestampRepresentationUnit),
          hasStopped_(false),
          fieldDelimiterSymbol_(forkedLogTraits.fieldDelimiterSymbol_),
          idleCycleNumber_(0),
          idlePeriod_(forkedLogTraits.idlePeriod_),
          threadID_(logTraits.options_.get<Defender::Common::LogOptions::OptionEnum::OptionThreadID>()) {
        signal_.add(forkedLogTraits.stopSignal_);
    } catch (const std::exception& excp) {
        fprintf(stderr,
                "%s[%d]: STD exception: [%s]\n",
                __FUNCTION__,
                getpid(),
                excp.what());
        throw;
    } catch (const boost::exception& excp) {
        fprintf(stderr,
                "%s[%d]: BOOST exception: [%s]\n",
                __FUNCTION__,
                getpid(),
                boost::diagnostic_information(excp).c_str());
        throw;
    } catch (...) {
        fprintf(stderr,
                "%s[%d]: Unknown/unsupported exception\n",
                __FUNCTION__,
                getpid());
        throw;
    }

    //!
    //! @brief Flush an extracted message
    //!
    //! @param[in] pid source side PID (process id)
    //! @param[in] message message to be flushed
    //!
    virtual void flushMessage(const pid_t pid, const MessageBody_t& message) = 0;

    //!
    //! @brief Flish a finalizing message
    //!
    //! @param[in] pid source side PID (process id)
    //!
    virtual void flushFinalMessage(const pid_t pid) = 0;

    //!
    //! @brief Flish a finalizing message if main application is stopping running
    //!
    //! @param[in] pid source side PID (process id)
    //!
    virtual void flushParentExitedMessage(const pid_t pid) = 0;

    //!
    //! @brief Flush output if no message has been posted for quite long time
    //!        period
    //!
    virtual void idleFlush() {
    }

    //!
    //! @brief Flushing routine called periodically
    //!
    //! @param[in] producer Message Producer PID (process id)
    //! @param[in] bCompleting completing flag that is et to `true` if Message
    //!                        Producer is stopping / has stopped running
    //!
    void doFlushing(const pid_t producer, const bool bCompleting = false) {
        MessageBody_t* pMsg = nullptr;
        std::size_t msgCount = 0;

        while (!this->segmentData_->hasSegmentError() && this->getMessage(pMsg)) {
            try {
                flushMessage(producer, *pMsg);
            } catch (...) {
                this->segmentData_->addDroppedMessage();
                this->segmentData_->markSegmentError();
                throw;
            }
            if (!this->releaseMessageChecked(*pMsg)) {
                hasStopped_ = true;
                clearHandlers();
                return;
            }
            msgCount++;
        }

        if (bCompleting) {
            //
            // Check if parent process keeps still running
            if (hasStopped_) {
                flushFinalMessage(producer);
            } else if (!producerProcessIsAlive()) {
                flushParentExitedMessage(producer);
                clearHandlers();
            }
        } else {
            if (msgCount == 0) {
                ///// if ((idleCycleNumber_ = ++idleCycleNumber_ % idlePeriod_) == 0) {
                idleCycleNumber_ = (idleCycleNumber_ + 1) % idlePeriod_;
                if (idleCycleNumber_ == 0) {
                    idleFlush();
                }
            }
        }
    }

    //!
    //! @brief Check if parent process (Message Producer) is still running
    //!
    //! @return `true` if Message Producer process is in alive state
    //!
    inline bool producerProcessIsAlive() const {
        const pid_t pid = this->segmentData_->getProducer();
        if (pid == -1) {
            return true;
        }
        return (kill(pid, 0) == 0);
    }

    //!
    //! @brief Timer callback invoked periodically
    //!
    //! @param ec error code set by ASIO engine if an issue has occurred
    //!
    void flushTimerHandler(const boost::system::error_code& ec) {
        //
        // Flush collected messages to the file
        if (ec == boost::asio::error::operation_aborted) {
            return;
        }

        flushTimerHandlerAction();
    }

    //!
    //! @brief Timer callback activity
    //!
    void flushTimerHandlerAction() {
        pid_t producer = this->segmentData_->getProducer();

        // if (producer == -1) {
        //     if (hasStopped_ == false) {
        //         flushTimer_.expires_after(flushPeriod_);
        //         flushTimer_.async_wait([=](const boost::system::error_code& ec) { this->flushTimerHandler(ec); });
        //     }
        // }

        doFlushing(producer);

        if (producerProcessIsAlive() && hasStopped_ == false) {
            flushTimer_.expires_after(flushPeriod_);
            flushTimer_.async_wait([this](const boost::system::error_code& ec) {
                flushTimerHandler(ec);
            });
        } else {
            doFlushing(producer, true);
        }
    }

    //!
    //! @brief Signal handler invoked due to stopping signal delivery to stop
    //!        Message Consumer process running
    //!
    //! @param[in] ec error code set by ASIO engine if an issue has occurred
    //! @param[in] signalNumber delivered signal number
    //!
    void stopSignalHandler(const boost::system::error_code& ec,
                           const int signalNumber) {
        if (ec == boost::asio::error::operation_aborted) {
            return;
        }
#ifdef FORKED_LOG_INTERNAL_PRINT
        fprintf(stderr,
                "[INFO][%u][%s]: killed by [%d] signal\n",
                getpid(),
                __FUNCTION__,
                signalNumber);
#endif //  FORKED_LOG_INTERNAL_PRINT
        pid_t producer = this->segmentData_->getProducer();
        flushTimer_.cancel();
        hasStopped_ = true;
        doFlushing(producer);
        doFlushing(producer, true);
    }

    //!
    //! @brief Clean up timer and signal handlers
    //!
    void clearHandlers() {
        flushTimer_.cancel();
        signal_.cancel();
    }

    //!
    //! Boost ASIO context
    //!
    boost::asio::io_context& ioService_;

    //!
    //! Log source option (put into resulting diagnostic message)
    //!
    std::string logSource_;

    //!
    //! Log source host name (put into resulting diagnostic message)
    //!
    std::string hostName_;

    //!
    //! Timer unit to set up periodic flushing process
    //!
    boost::asio::steady_timer flushTimer_;

    //!
    //! Signal set unit (used for stopping signal handling)
    //!
    boost::asio::signal_set signal_;

    //!
    //! Flush period
    //!
    ForkedLogTraits::FlushPeriod_t flushPeriod_;

    //!
    //! Time Representation Unit
    //!
    ITimestampRepresentationUnitSPtr_t timestampRepresentationUnit_;

    //!
    //! Flag set to `true` if Message Consumer process has been stopped due to
    //! stopping signal delivery
    //!
    bool hasStopped_;

    //!
    //! Field delimiter symbol (used to compose resulting diagnostic message)
    //!
    char fieldDelimiterSymbol_;

    //!
    //! Idle cycle count; it is incremented in periodically invoked flushing
    //! procedure (see @ref ForkedLoggerMessageConsumer::doFlushing) if no
    //! any messages have been posted
    //!
    std::size_t idleCycleNumber_;

    //!
    //! Idle period (in cycle number), if
    //! @ref ForkedLoggerMessageConsumer::idleCycleNumber_ reaches
    //! @ref ForkedLoggerMessageConsumer::idlePeriod_ flushing procedure does
    //! force flushing to complete synchronization of diagnostic message storage
    //! (e.g. a file)
    //!
    std::size_t idlePeriod_;

    //!
    //! Option saying if a source thread id is added into a log record
    //!
    bool threadID_;
};

template <std::size_t MessageLength> using ForkedLoggerMessageConsumerSPtr = std::shared_ptr<ForkedLoggerMessageConsumer<MessageLength>>;

//!
//! @ingroup forked_logger
//!
//! @brief Forked Logger (client API)
//!
//! @tparam MessageLength MPMC queue capacity
//!
template <std::size_t MessageLength> class ForkedLogger: public ForkedMessagePipeProducer<MessageLength> {
public:
    using ForkedMessagePipeProducer_t = ForkedMessagePipeProducer<MessageLength>;
    using ForkedLoggerMessageConsumerSPtr_t = ForkedLoggerMessageConsumerSPtr<MessageLength>;
    using Message_t = typename ForkedMessagePipeProducer_t::Message_t;
    using MessageBody_t = typename ForkedMessagePipeProducer_t::MessageBody_t;

    //!
    //! @brief Max length of a message
    //!
    static constexpr std::size_t MaxMessageLength = MessageLength;

    //!
    //! @brief Default number of idle cycles (no messages posted) after forcing
    //!        flush is done (useful for file destination mode)
    //!
    static constexpr std::size_t DefaultAttemptNumber = 50;

    //!
    //! @brief Destructor
    //!
    virtual ~ForkedLogger() override {
        //
        // Stop flushing process
        // Note: flushing process keeps this value "-1"!
        if (keepFlushProcessRunning_ == false) {
            pid_t pid = this->segmentData_->getConsumer();
            this->segmentData_->resetConsumer();

            if (pid != -1) {
                int status = -1;

                //
                // NOTE: as flushing process is spawned by using of double fork
                //       message producer is not its parent (its parent is `init`)
                //       thus flushing process can be just stopped, it is not
                //       necessary to call waitpid() or omething like this
                if (kill(pid, stopSignal_) == 0) {
                    //
                    // Waiting for flushing process stops running and clean up
                    // runtime environment
                    int status = 0;
                    if (waitpid(pid, &status, 0) == 0) {
                        fprintf(stderr,
                                "Consumer process [%d] has stopped running",
                                pid);
                        this->cleanUpShMemSegment();
                    }
                }
            } else {
                fprintf(stderr,
                        "Consumer process id cannot be read from Shared Memory Segment\n");
            }
        }
    }

    //!
    //! @brief Start / finalize fork / daemonize operations
    //!
    //! @details This method is intended to be called when fork/daemonizing
    //!          procedure  is going to be applied; `false` value of passed
    //!          `flag` parameter means given process will be respnsible to stop
    //!          message consumer process running when given one stops running
    //!          itself;
    //!          `true` value means given process just keeps message consumer
    //!          process running when given will be stopped
    //!
    //! @param[in] flag boolean flag if Message Consumer process should be
    //!                 stopped (`false`) or kept running (`true`)
    //!
    //! @return old value of changed flag
    //!
    inline bool keepFlushProcessRunning(const bool flag = true) {
        return keepFlushProcessRunning_.exchange(flag, std::memory_order_acq_rel);
    }

    //!
    //! @brief Allows to get known if logger has switched into `silent` mode
    //!
    //! @details `silent` mode means the logger has into a severe issie (e.g.
    //!          consume process has stopped unexpectedly) and it cannot
    //!          publish any diagnstic message as it is facing to get into the
    //!          deadlock and affect calling program
    //!
    //! @return `true` if logger is running in silent mode (`false` means it is
    //!          running properly)
    //!
    inline bool silent() {
        return silentMode_.load(std::memory_order_consume);
    }

    //!
    //! @brief Get total number of messages dropped due to publish/release
    //!        failures (shared between producer, fork children and consumer)
    //!
    //! @return number of dropped messages
    //!
    inline std::uint64_t droppedMessages() const noexcept {
        return this->segmentData_ != nullptr ? this->segmentData_->getDroppedMessages() : 0;
    }

    //!
    //! @brief Check if shared memory segment has been marked as broken
    //!
    //! @details A broken segment means the slot lifecycle invariant has been
    //!          violated; the logger degrades to silent mode and requires
    //!          application restart.
    //!
    //! @return `true` if segment is marked as broken
    //!
    inline bool segmentError() const noexcept {
        return this->segmentData_ != nullptr && this->segmentData_->hasSegmentError();
    }

    //!
    //! @brief Reset Message Producer PID (process ID)
    //!
    //! @details this method is invoked by the process that wanted to get a
    //!          message producer; `false` means message producer process
    //!          PID is set to `-1` that in the turn causes message consumer
    //!          process not to check if producing process is alive and not
    //!          to flush collected messages;
    //!          passed `true` value means calling process becames the message
    //!          producer; that in the turn causes message consumer process to
    //!          start checking message producer availability againg and go on
    //!          flushing collected messages;
    //!          usually given method is invoked in parent/child process scopes
    //!          to switch logging from the parrent to the child, e.g.
    //!
    //!          resetMessageProducer(false);
    //!          keepFlushProcessRunning(true);
    //!          pid_t pid = fork();
    //!          if (pid == 0) {
    //!             /* Child process becomes the message producer */
    //!             resetMessageProducer(true);
    //!             keepFlushProcessRunning(false);
    //!          } else if (pid < 0) {
    //!             /* An issue has occured, parent would like to keep logging */
    //!             resetMessageProducer(true);
    //!             keepFlushProcessRunning(false);
    //!             exit(1);
    //!          } else {
    //!             /* Parent process stops running */
    //!             exit(0);
    //!          }
    //! @param[in] flag boolean flag if Message Producer updates process id
    //!                 (`true`) (see @ref MessagePipeBase::SharedMemorySegment)
    //!                 or reset it to switch off check alive state of Message
    //!                 Producer
    //!
    inline void resetMessageProducer(const bool flag = false) {
        if (flag) {
            this->segmentData_->resetProducer(getpid());
        } else {
            this->segmentData_->resetProducer();
        }
    }

    //!
    //! @brief Publish EMERG diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void emerg(const char* format,
                      ...) __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logva(Defender::Common::LogPriority::Emerg, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish EMERG diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void emerg(const int signal,
                      const char* format,
                      ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logva(signal, Defender::Common::LogPriority::Emerg, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish EMERG diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void emergt(const Defender::Common::tid_t tid,
                       const char* format,
                       ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logvat(tid, Defender::Common::LogPriority::Emerg, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish EMERG diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void emergt(const Defender::Common::tid_t tid,
                       const int signal,
                       const char* format,
                       ...) __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logvat(tid, signal, Defender::Common::LogPriority::Emerg, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish FATAL diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void fatal(const char* format,
                      ...) __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logva(Defender::Common::LogPriority::Fatal, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish FATAL diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void fatal(const int signal,
                      const char* format,
                      ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logva(signal, Defender::Common::LogPriority::Fatal, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish FATAL diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void fatalt(const Defender::Common::tid_t tid,
                       const char* format,
                       ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logvat(tid, Defender::Common::LogPriority::Fatal, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish FATAL diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void fatalt(const Defender::Common::tid_t tid,
                       const int signal,
                       const char* format,
                       ...) __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logvat(tid, signal, Defender::Common::LogPriority::Fatal, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ALERT diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void alert(const char* format,
                      ...) __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logva(LogPriority::Alert, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ALERT diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void alert(const int signal,
                      const char* format,
                      ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logva(signal, Defender::Common::LogPriority::Alert, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ALERT diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void alertt(const Defender::Common::tid_t tid,
                       const char* format,
                       ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logvat(tid, Defender::Common::LogPriority::Alert, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ALERT diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void alertt(const Defender::Common::tid_t tid,
                       const int signal,
                       const char* format,
                       ...) __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logvat(tid, signal, Defender::Common::LogPriority::Alert, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish CRIT diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void crit(const char* format,
                     ...) __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logva(Defender::Common::LogPriority::Crit, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish CRIT diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void crit(const int signal,
                     const char* format,
                     ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logva(signal, Defender::Common::LogPriority::Crit, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish CRIT diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void critt(const Defender::Common::tid_t tid,
                      const char* format,
                      ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logvat(tid, Defender::Common::LogPriority::Crit, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish CRIT diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void critt(const Defender::Common::tid_t tid,
                      const int signal,
                      const char* format,
                      ...) __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logvat(tid, signal, Defender::Common::LogPriority::Crit, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ERROR diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void error(const char* format,
                      ...) __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logva(Defender::Common::LogPriority::Error, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ERROR diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void error(const int signal,
                      const char* format,
                      ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logva(signal, Defender::Common::LogPriority::Error, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ERROR diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void errort(const Defender::Common::tid_t tid,
                       const char* format,
                       ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logvat(tid, Defender::Common::LogPriority::Error, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ERROR diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void errort(const Defender::Common::tid_t tid,
                       const int signal,
                       const char* format,
                       ...) __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logvat(tid, signal, Defender::Common::LogPriority::Error, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish WARN diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void warn(const char* format,
                     ...) __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logva(Defender::Common::LogPriority::Warn, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish WARN diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void warn(const int signal,
                     const char* format,
                     ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logva(signal, Defender::Common::LogPriority::Warn, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish WARN diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void warnt(const Defender::Common::tid_t tid,
                      const char* format,
                      ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logvat(tid, Defender::Common::LogPriority::Warn, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish WARN diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void warnt(const Defender::Common::tid_t tid,
                      const int signal,
                      const char* format,
                      ...) __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logvat(tid, signal, Defender::Common::LogPriority::Warn, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish NOTICE diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void notice(const char* format,
                       ...) __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logva(Defender::Common::LogPriority::Notice, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish NOTICE diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void notice(const int signal,
                       const char* format,
                       ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logva(signal, Defender::Common::LogPriority::Notice, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish NOTICE diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void noticet(const Defender::Common::tid_t tid,
                        const char* format,
                        ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logvat(tid, Defender::Common::LogPriority::Notice, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish NOTICE diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void noticet(const Defender::Common::tid_t tid,
                        const int signal,
                        const char* format,
                        ...) __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logvat(tid, signal, Defender::Common::LogPriority::Notice, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish INFO diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void info(const char* format,
                     ...) __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logva(Defender::Common::LogPriority::Info, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish INFO diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void info(const int signal,
                     const char* format,
                     ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logva(signal, Defender::Common::LogPriority::Info, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish INFO diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void infot(const Defender::Common::tid_t tid,
                      const char* format,
                      ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logvat(tid, Defender::Common::LogPriority::Info, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish INFO diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void infot(const Defender::Common::tid_t tid,
                      const int signal,
                      const char* format,
                      ...) __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logvat(tid, signal, Defender::Common::LogPriority::Info, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish DEBUG diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void debug(const char* format,
                      ...) __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logva(Defender::Common::LogPriority::Debug, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish DEBUG diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void debug(const int signal,
                      const char* format,
                      ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logva(signal, Defender::Common::LogPriority::Debug, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish DEBUG diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void debugt(const Defender::Common::tid_t tid,
                       const char* format,
                       ...) __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logvat(tid, Defender::Common::LogPriority::Debug, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish DEBUG diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    inline void debugt(const Defender::Common::tid_t tid,
                       const int signal,
                       const char* format,
                       ...) __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logvat(tid, signal, Defender::Common::LogPriority::Debug, format, args);
        va_end(args);
    }

    //!
    //! @brief Check if publishing of EMERG messages is allowed
    //!
    //! @return `true` if EMERG messages are allowed,
    //!         `false` if EMERG messages are disabled
    //!
    inline bool isEmergEnabled() const {
        return (toIntegral(logPriority_.load(std::memory_order_relaxed)) >= toIntegral(Defender::Common::LogPriority::Emerg));
    }

    //!
    //! @brief Check if publishing of FATAL messages is allowed
    //!
    //! @return `true` if FATAL messages are allowed,
    //!         `false` if FATAL messages are disabled
    //!
    inline bool isFatalEnabled() const {
        return (toIntegral(logPriority_.load(std::memory_order_relaxed)) >= toIntegral(Defender::Common::LogPriority::Fatal));
    }

    //!
    //! @brief Check if ALERT publishing of  messages is allowed
    //!
    //! @return `true` if ALERT messages are allowed,
    //!         `false` if ALERT messages are disabled
    //!
    inline bool isAlertEnabled() const {
        return (toIntegral(logPriority_.load(std::memory_order_relaxed)) >= toIntegral(Defender::Common::LogPriority::Alert));
    }

    //!
    //! @brief Check if publishing of CRIT messages is allowed
    //!
    //! @return `true` if CRIT messages are allowed,
    //!         `false` if CRIT messages are disabled
    //!
    inline bool isCritEnabled() const {
        return (toIntegral(logPriority_.load(std::memory_order_relaxed)) >= toIntegral(Defender::Common::LogPriority::Crit));
    }

    //!
    //! @brief Check if publishing of ERROR messages is allowed
    //!
    //! @return `true` if ERROR messages are allowed,
    //!         `false` if ERROR messages are disabled
    //!
    inline bool isErrorEnabled() const {
        return (toIntegral(logPriority_.load(std::memory_order_relaxed)) >= toIntegral(Defender::Common::LogPriority::Error));
    }

    //!
    //! @brief Check if PROD mode is activated
    //!
    //! @return `true` if PROD mode is activated,
    //!         `false` if PROD mode is disabled
    //!
    inline bool isProdMode() const {
        return (prodMode_.load(std::memory_order_relaxed));
    }

    //!
    //! @brief Check if publishing of WARN messages is allowed
    //!
    //! @return `true` if WARN messages are allowed,
    //!         `false` if WARN messages are disabled
    //!
    inline bool isWarnEnabled() const {
        return (toIntegral(logPriority_.load(std::memory_order_relaxed)) >= toIntegral(Defender::Common::LogPriority::Warn));
    }

    //!
    //! @brief Check if publishing of NOTICE messages is allowed
    //!
    //! @return `true` if NOTICE messages are allowed,
    //!         `false` if NOTICE messages are disabled
    //!
    inline bool isNoticeEnabled() const {
        return (toIntegral(logPriority_.load(std::memory_order_relaxed)) >= toIntegral(Defender::Common::LogPriority::Notice));
    }

    //!
    //! @brief Check if publishing of INFO messages is allowed
    //!
    //! @return `true` if INFO messages are allowed,
    //!         `false` if INFO messages are disabled
    //!
    inline bool isInfoEnabled() const {
        return (toIntegral(logPriority_.load(std::memory_order_relaxed)) >= toIntegral(Defender::Common::LogPriority::Info));
    }

    //!
    //! @brief Check if publishing of DEBUG messages is allowed
    //!
    //! @return `true` if DEBUG messages are allowed,
    //!         `false` if DEBUG messages are disabled
    //!
    inline bool isDebugEnabled() const {
        return (toIntegral(logPriority_.load(std::memory_order_relaxed)) >= toIntegral(Defender::Common::LogPriority::Debug));
    }

    //!
    //! @brief Increase Log Priority level (increase log detail level)
    //!
    inline void increaseLogPriorityLevel() {
        auto value = toIntegral(logPriority_.load(std::memory_order_relaxed));
        if (value < toIntegral(LogPriority::Debug)) {
            logPriority_.store(static_cast<LogPriority>(++value),
                               std::memory_order_release);
        }
    }

    //!
    //! @brief Decrease Log Priority level (decrease log detail level)
    //!
    inline void decreaseLogPriorityLevel() {
        auto value = toIntegral(logPriority_.load(std::memory_order_relaxed));
        if (value > toIntegral(LogPriority::Emerg)) {
            logPriority_.store(static_cast<LogPriority>(--value),
                               std::memory_order_release);
        }
    }

    //!
    //! @brief Activate PROD mode
    //!
    inline void turnLogFacilitiesIntoProdMode() {
        logPriority_.store(LogPriority::Error,
                           std::memory_order_release);
        prodMode_.store(true,
                        std::memory_order_release);
    }

    //!
    //! @brief Activate INFO mode
    //!
    inline void turnLogFacilitiesIntoInfoMode() {
        logPriority_.store(LogPriority::Info,
                           std::memory_order_release);
    }

protected:
    using LogPriority_t = std::atomic<Defender::Common::LogPriority>;
    using ProcessForkedLoggerMap_t = std::unordered_map<pid_t, std::atomic<ForkedLogger<MessageLength>*>>;
    using ConsumerBuilder_t = std::function<ForkedLoggerMessageConsumerSPtr_t(boost::asio::io_context&)>;

    static constexpr auto StartUpPeriod = std::chrono::duration<std::size_t>{1};

    ForkedLogger() = delete;

    //!
    //! @brief Constructor
    //!
    //! @param[in] logTraits Logger options
    //! @param[in] forkedLogTraits Forked Logger specific options
    //! @param[in] cpuAffinityPolicy CPU Affinity Policy unit
    //! @param[in] perm access permissions applied to created shared memory
    //!                 segment
    //!
    ForkedLogger(const Defender::Common::LogTraits& logTraits,
                 const Defender::Common::ForkedLogTraits& forkedLogTraits,
                 const Defender::Common::IProcessCPUAffinityPolicyUnitSPtr_t& cpuAffinityPolicy,
                 const boost::interprocess::permissions& perm = boost::interprocess::permissions())
        : ForkedMessagePipeProducer_t(logTraits.options_,
                                      forkedLogTraits.sharedMemorySegmentName_,
                                      forkedLogTraits.messageQueueSize_,
                                      perm),
          logPriority_(logTraits.logPriority_),
          logSource_(logTraits.logSource_),
          hostName_(forkedLogTraits.hostName_),
          cpuAffinityPolicy_(cpuAffinityPolicy),
          flushPeriod_(forkedLogTraits.flushPeriod_),
          stopSignal_(forkedLogTraits.stopSignal_),
          maxAttemptNumber_(forkedLogTraits.maxAttemptNumber_),
          keepFlushProcessRunning_(false),
          silentMode_(false) {
        this->segmentData_->resetProducer(getpid());
    }

    //!
    //! @brief Check if an operation can go on
    //!
    //! @detail As total number of attepts to put a message index of populated
    //!         message into appropriate queue is unknown we can just stop
    //!         trying if `consumer` process is not available (due to any
    //!         reasons); thus this routine returns `true` even attempt number
    //!         has exhausted
    //!
    //! @param[in] iterationCount iteration number
    //!
    //! @return `true` if calling routine can go on doing
    //!
    virtual bool checkAttemptState(const std::size_t iterationCount) {
        if (this->segmentData_->hasSegmentError()) {
            silentMode_.store(true, std::memory_order_release);
            return false;
        }
        if (iterationCount < maxAttemptNumber_) {
            return true;
        }
        if (silent()) {
            return false;
        }
        //
        // Due to performance reasons `consumer` process state is checked once
        // every `maxAttemptNumber_` attempts
        if ((iterationCount % maxAttemptNumber_) == 0) {
            pid_t pid = this->segmentData_->getConsumer();
            if (pid == -1) {
#ifdef FORKED_LOG_INTERNAL_PRINT
                fprintf(stderr,
                        "[WARN][%s][%d][%d]: Unable to put/release a message at [%lu] request iteration "
                        "as Flushing Process has already stopped [%d]\n",
                        __FUNCTION__,
                        getpid(),
                        Defender::Common::getTid(),
                        iterationCount,
                        pid);
#endif //  FORKED_LOG_INTERNAL_PRINT
                silentMode_.store(true, std::memory_order_release);
                return false;
            }
#if 1
            if ((iterationCount % (maxAttemptNumber_ * 8)) == 0) {
#ifdef FORKED_LOG_INTERNAL_PRINT
                fprintf(stderr,
                        "[WARN][%s][%d][%d]: "
                        "Unable to put/release a message at [%lu] request iteration "
                        "check if Consumer Process [%d] is alive\n",
                        __FUNCTION__,
                        getpid(),
                        Defender::Common::getTid(),
                        iterationCount,
                        pid);
#endif //  FORKED_LOG_INTERNAL_PRINT
                if (kill(pid, 0) != 0) {
#ifdef FORKED_LOG_INTERNAL_PRINT
                    fprintf(stderr,
                            "[WARN][%s][%d][%d]: Unable to put/release a message at [%lu] request iteration "
                            "as Flushing Process has already stopped [%d]\n",
                            __FUNCTION__,
                            getpid(),
                            Defender::Common::getTid(),
                            iterationCount,
                            pid);
#endif //  FORKED_LOG_INTERNAL_PRINT
                    silentMode_.store(true, std::memory_order_release);
                    return false;
                }
            }
#endif
        }
        return true;
    }

    //!
    //! @brief Count a discarded reserved message and return its slot
    //!
    //! @param[in] msg reserved message body instance
    //!
    void abandonReservedMessage(MessageBody_t* msg) noexcept {
        this->segmentData_->addDroppedMessage();
        this->returnReservedMessage(*msg);
    }

    //!
    //! @brief Prepare a log message and put it into MPMC queue
    //!
    //! @param[in] tid source thread TID (thread ID)
    //! @param[in] logPriority message log priority
    //! @param[in] format message format
    //! @param[in] va list of arguments used to compose diagnostic message
    //!
    void logvat(const Defender::Common::tid_t tid,
                const Defender::Common::LogPriority logPriority,
                const char* format,
                va_list va) {
#ifdef FORKED_LOG_INTERNAL_PRINT
        fprintf(stderr,
                "%s: %d\n",
                __FUNCTION__,
                tid);
#endif //  FORKED_LOG_INTERNAL_PRINT
        MessageBody_t* pMsg = nullptr;
        auto func = [this](const std::size_t count) {
            return this->checkAttemptState(count);
        };
        //
        // Check if `consumer` process is available
        if (this->checkAttemptState(maxAttemptNumber_) == false) {
            return;
        }
        if (!this->reserveMessage(pMsg, func)) {
            this->segmentData_->addDroppedMessage();
            return;
        }
        //
        // If the message is not published (publish attempt failed or an
        // exception interrupted formatting) the reserved slot is returned
        // back to the free queue so the slot lifecycle invariant is preserved
        // and the message is counted as dropped.
        bool published = false;
        try {
            clock_gettime(CLOCK_REALTIME, &pMsg->timestamp_);
            pMsg->logPriority_ = logPriority;
            pMsg->tid_ = tid;
            vsnprintf(pMsg->message_.data(), pMsg->message_.size(), format, va);
            published = this->pushMessage(*pMsg, func);
        } catch (...) {
            abandonReservedMessage(pMsg);
            throw;
        }
        if (!published) {
            abandonReservedMessage(pMsg);
        }
    }

    //!
    //! @brief Signal-oriented overload of `logvat`
    //!
    //! @details The `signal` parameter is kept for API compatibility with
    //!          signal-oriented loggers/macros; the message is published
    //!          through the ordinary logging path.
    //!
    //! @warning This method is **not** async-signal-safe and must not be
    //!          called from a POSIX signal handler until a dedicated
    //!          signal-safe API is designed.
    //!
    //! @param[in] tid source thread TID (thread ID)
    //! @param[in] signal delivered signal number (unused)
    //! @param[in] logPriority message log priority
    //! @param[in] format message format
    //! @param[in] va list of arguments used to compose diagnostic message
    //!
    void logvat(const Defender::Common::tid_t tid,
                const int signal,
                const Defender::Common::LogPriority logPriority,
                const char* format,
                va_list va) {
        (void)signal;
        logvat(tid, logPriority, format, va);
    }

    //!
    //! @brief Prepare a log message and put it into MPMC queue
    //!
    //! @param[in] logPriority message log priority
    //! @param[in] format message format
    //! @param[in] va list of arguments used to compose diagnostic message
    //!
    void logva(const Defender::Common::LogPriority logPriority,
               const char* format,
               va_list va) {
        logvat(TIDUnknown, logPriority, format, va);
    }

    //!
    //! @brief Signal-oriented overload of `logva`
    //!
    //! @details The `signal` parameter is kept for API compatibility with
    //!          signal-oriented loggers/macros; the message is published
    //!          through the ordinary logging path.
    //!
    //! @warning This method is **not** async-signal-safe and must not be
    //!          called from a POSIX signal handler until a dedicated
    //!          signal-safe API is designed.
    //!
    //! @param[in] signal delivered signal number (unused)
    //! @param[in] logPriority message log priority
    //! @param[in] format message format
    //! @param[in] va list of arguments used to compose diagnostic message
    //!
    void logva(const int signal,
               const Defender::Common::LogPriority logPriority,
               const char* format,
               va_list va) {
        (void)signal;
        logva(logPriority, format, va);
    }

    //!
    //! @brief Start Message Consumer (message flushing) process
    //!
    //! @param[in] consumerBuilder Message Consumer abstract builder
    //!
    void startFlushingProcess(const ConsumerBuilder_t& consumerBuilder) {
        startFlushingProcess(buildTimestampRepresentationUnit(this->options_),
                             consumerBuilder);
    }

    //!
    //! @brief Start Message Consumer (message flushing) process
    //!
    //! @param[in] timestampRepresentationUnit Timestamp Representation Unit
    //! @param[in] consumerBuilder Message Consumer abstract builder
    //!
    void startFlushingProcess(const ITimestampRepresentationUnitSPtr_t& timestampRepresentationUnit,
                              const ConsumerBuilder_t& consumerBuilder) {
        bool flag = keepFlushProcessRunning(true);
        pid_t pid = doubleFork(false, false);
        if (pid < 0) {
            auto error = std::format("Unable to fork flushing process "
                                     "due to occurred issue: [{}][{}]",
                                     errno,
                                     strerror(errno));
            throw std::runtime_error(std::move(error));
        }
        if (pid == 0) {
            //
            // Flushing (consumer) process
            ForkedLoggerMessageConsumerSPtr_t flushingProcess;
            boost::asio::io_context ioService;
            try {
                this->segmentData_->resetConsumer(getpid());
#ifdef FORKED_LOG_INTERNAL_PRINT
                fprintf(stderr,
                        "%s[%d]: start process\n",
                        __FUNCTION__,
                        getpid());
#endif //  FORKED_LOG_INTERNAL_PRINT
                // It is a good time to set up proper CPU affinity
                if (cpuAffinityPolicy_) {
                    (*cpuAffinityPolicy_)();
                }
                flushingProcess = consumerBuilder(ioService);
#ifdef FORKED_LOG_INTERNAL_PRINT
                fprintf(stderr,
                        "%s[%d]: flushingProcess: [%p]",
                        __FUNCTION__,
                        getpid(),
                        flushingProcess);
#endif //  FORKED_LOG_INTERNAL_PRINT
                flushingProcess->run();
                ioService.run();
#ifdef FORKED_LOG_INTERNAL_PRINT
                fprintf(stderr,
                        "%s[%d]: finish process\n",
                        __FUNCTION__,
                        getpid());
#endif //  FORKED_LOG_INTERNAL_PRINT
                flushingProcess.reset();
            } catch (const std::exception& excp) {
                fprintf(stderr,
                        "%s[%d]: STD exception: [%s]\n",
                        __FUNCTION__,
                        getpid(),
                        excp.what());
                ioService.stop();
                flushingProcess.reset();
                exit(1);
            } catch (const boost::exception& excp) {
                fprintf(stderr,
                        "%s[%d]: BOOST exception: [%s]\n",
                        __FUNCTION__,
                        getpid(),
                        boost::diagnostic_information(excp).c_str());
                ioService.stop();
                flushingProcess.reset();
                exit(2);
            } catch (...) {
                fprintf(stderr,
                        "%s[%d]: Unknown/unsupported exception\n",
                        __FUNCTION__,
                        getpid());
                ioService.stop();
                flushingProcess.reset();
                exit(3);
            }
#ifdef FORKED_LOG_INTERNAL_PRINT
            fprintf(stderr,
                    "%s: exit process: [%d]\n",
                    __FUNCTION__,
                    getpid());
#endif //  FORKED_LOG_INTERNAL_PRINT
            exit(0);
        }

        //
        // Parent (main) process
#ifdef FORKED_LOG_INTERNAL_PRINT
        fprintf(stderr,
                "Spawned process: [%d]\n",
                pid);
#endif //  FORKED_LOG_INTERNAL_PRINT
        pid_t p = pid;
        keepFlushProcessRunning(flag);

        //
        // Waiting a bit until flushing process starts running and check its state
        // usleep(StartUpPeriod);
        // auto ts = std::chrono::high_resolution_clock::now() + StartUpPeriod;
        // std::this_thread::sleep_until(ts);
        std::this_thread::sleep_for(StartUpPeriod);
        if ((p = this->segmentData_->getConsumer()) <= 0) {
            auto error = std::format("Unable to start daemonized Forked Logger flushing process properly: "
                                     "expected flushing process id [{}] read from shared segment: [{}]",
                                     pid,
                                     p);
            throw std::runtime_error(std::move(error));
        }
        if (kill(p, 0) != 0) {
            auto error = std::format("Unable to get known if flushing process [{}] "
                                     "(expected value: [{}]) has started properly due to occurred issue: [{}][{}]",
                                     p,
                                     pid,
                                     errno,
                                     strerror(errno));
            throw std::runtime_error(std::move(error));
        }
    }

    //!
    //! Log Priority value
    //!
    LogPriority_t logPriority_;

    //!
    //! Log source (application acronym)
    //!
    std::string logSource_;

    //!
    //! Host name where application is running
    //!
    std::string hostName_;

    //!
    //! CPU Affinity Policy unit
    //!
    Defender::Common::IProcessCPUAffinityPolicyUnitSPtr_t cpuAffinityPolicy_;

    //!
    //! Timestamp Representation Unit
    //!
    ITimestampRepresentationUnitSPtr_t timestampRepresentationUnit_;

    //!
    //! Flush period flushing (Mesage Consumer) process extracts posted messages
    //! and puts them to the destination (file, stream, etc.)
    //!
    ForkedLogTraits::FlushPeriod_t flushPeriod_;

    //!
    //! Signal used to stop fluhing process running
    //!
    int stopSignal_;

    //!
    //! Flag if PROD mode is choosen
    //!
    std::atomic<bool> prodMode_;

    //!
    //! Max number od attempts to push/pop a messages to/from MPMC queue
    //!
    std::size_t maxAttemptNumber_;

    //!
    //! Boolean flag says if flushing process should go on running even message
    //! producer is going to stop
    //!
    std::atomic<bool> keepFlushProcessRunning_;

    //!
    //! Boolean flag automatically set to true if logger instance runs into a
    //! severe issue; in `silent` mode logger keeps running but it cannot
    //! publish any message as it is facing to get into a deadlock
    //!
    std::atomic<bool> silentMode_;

    template <class LoggerImplType> friend class ForkedLoggerWrapper;
};

template <std::size_t MessageLength> using ForkedLoggerSPtr = std::shared_ptr<ForkedLogger<MessageLength>>;

//!
//! @brief Represent log priority value in human readable hormat
//!
//! @param[in] logPriority log priority value
//!
//! @return string with log priority value in human readable hormat
//!
inline const std::string& toString(const Defender::Common::LogPriority& logPriority) {
    static constexpr std::array<std::string, 9> str = {
        "EMERG",
        "FATAL",
        "ALERT",
        "CRIT",
        "ERROR",
        "WARN",
        "NOTICE",
        "INFO",
        "DEBUG"
    };

    return str[toIntegral(logPriority) - 0x1100];
}

}  // namespace Common
}  // namespace Defender
