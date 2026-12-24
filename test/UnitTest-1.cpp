// File		:UnitTest-1.cpp
// Author	:Victor Kovalevich
// Created	:Tue Oct 27 22:57:39 +03 2020
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include "Defender/Common/MPMCBoundedQueue.h"
#include "Defender/Common/Impl/ForkedLogBase.h"
#include <boost/lexical_cast.hpp>
#include <boost/test/unit_test.hpp>
#include <boost/interprocess/managed_shared_memory.hpp>
#include <functional>
#include <thread>
#include <random>
#include <iomanip>
#include <format>
#include <string>
#include <vector>
#include <limits>
#include <cstdio>
#include <set>
#include <stdexcept>
#include <unistd.h>

using namespace Defender;
using namespace Defender::Common;

namespace bip = boost::interprocess;

namespace {
const std::chrono::nanoseconds testNanoseconds(10);

struct QueueValue {
    std::uint64_t f1_;
    std::uint32_t f2_;
    bool f3_;
};

using AlignedNodeStorage_t = AlignedMPMCBQueueNodeStraights<QueueValue>::AlignedNodeStorage_t;
using ShMemQueueAllocator = bip::allocator<AlignedNodeStorage_t,
                                           bip::managed_shared_memory::segment_manager>;

using QueueStd_t = Defender::Common::MPMCBoundedQueue<QueueValue>;
using QueueShMem_t = Defender::Common::MPMCBoundedQueue<QueueValue,
                                                         ShMemQueueAllocator>;

const std::size_t Capacity = 4 * 1024;
const std::size_t Iterations = 128 * Capacity + 177;
const std::size_t MaxAttempts = 102400 * 2;
const std::size_t MaxSleepAttemps = 16;
const std::size_t SleepPeriod = 5;

class Fixture {
public:
    inline Fixture() {
    }
};

template <class Queue> void
consumer(Queue& q,
         std::size_t& receivedCount,
         typename Queue::Type_t& res,
         std::size_t& lastIterationAttempts) {
    while (true) {
        typename Queue::Type_t v({0, 0, false});

        std::size_t attempts = MaxAttempts;
        std::size_t sleepAttepts = MaxSleepAttemps;
        bool r = false;

        while (attempts) {
            if ((r = q.pop(v)) == true) {
                break;
            }

            if (--attempts == 0 && --sleepAttepts) {
                BOOST_TEST_MESSAGE("WARN: "
                                   << "Unable to pop new item at ["
                                   << receivedCount
                                   << "] iteration, ["
                                   << MaxAttempts
                                   << "] has exhausted, sleep for ["
                                   << SleepPeriod
                                   << "] microseconds");
                std::this_thread::sleep_for(std::chrono::microseconds(SleepPeriod));
                attempts = MaxAttempts;
            }
        }

        if (r == false && attempts == 0) {
            BOOST_TEST_MESSAGE("ERROR: "
                               << "Unable to pop new item at ["
                               << receivedCount
                               << "] iteration, ["
                               << MaxAttempts
                               << "]["
                               << MaxSleepAttemps
                               << "] has exhausted");
            lastIterationAttempts = MaxAttempts;
            res.f3_ = false;
            return;
        }

        res.f1_ ^= v.f1_;
        res.f2_ ^= v.f2_;
        res.f3_ = v.f3_;
        receivedCount++;

        if (res.f3_ == true) {
            return;
        }
    }
}

struct ShMemRemove {
    static const char* SharedMemorySegmentName;

    ShMemRemove() {
        bip::shared_memory_object::remove(SharedMemorySegmentName);
    }

    ~ShMemRemove() {
        bip::shared_memory_object::remove(SharedMemorySegmentName);
    }
};

const char* ShMemRemove::SharedMemorySegmentName = "SH-MEM-UnitTest-1";

template <class Queue> void
doTest(Queue& q) {
    typename Queue::Type_t producerData({0, 0, false});
    typename Queue::Type_t consumerData({0, 0, false});
    std::size_t publishedMsgs = 0;
    std::size_t receivedMsgs = 0;

    std::random_device gen;
    std::uniform_int_distribution<std::uint64_t> d64(0, ~0);
    std::uniform_int_distribution<std::uint32_t> d32(0, ~0);

    BOOST_TEST_MESSAGE("Start consumer thread running");

    size_t lastIterationAttempts = 0;

    std::jthread conThread(consumer<Queue>,
                           std::ref(q),
                           std::ref(receivedMsgs),
                           std::ref(consumerData),
                           std::ref(lastIterationAttempts));

    for (std::size_t idx = 0; idx < Iterations; idx++) {
        std::size_t attempts = MaxAttempts;
        std::size_t sleepAttepts = MaxSleepAttemps;
        bool res = false;

        std::uint64_t v64 = d64(gen);
        std::uint32_t v32 = d32(gen);

        while (attempts) {
            bool last = (idx + 1 == Iterations);

            if ((res = q.push(typename Queue::Type_t({v64, v32, last}))) == true) {
                break;
            }

            if (--attempts == 0 && --sleepAttepts) {
                BOOST_TEST_MESSAGE("WARN: "
                                   << "Unable to push new item at ["
                                   << idx
                                   << "] iteration, ["
                                   << MaxAttempts
                                   << "] has exhausted, sleep for ["
                                   << SleepPeriod
                                   << "] microseconds");
                std::this_thread::sleep_for(std::chrono::microseconds(SleepPeriod));
                attempts = MaxAttempts;
            }
        }

        if (res == false && attempts == 0) {
            BOOST_TEST_MESSAGE("ERROR: Unable to push new item at ["
                               << idx
                               << "] iteration, ["
                               << MaxAttempts
                               << "] has exhausted");
            break;
        }

        publishedMsgs++;
        producerData.f1_ ^= v64;
        producerData.f2_ ^= v32;
    }

    conThread.join();

    BOOST_TEST_MESSAGE("Consumer thread has stopped running");

    BOOST_REQUIRE_EQUAL(lastIterationAttempts, 0);
    BOOST_REQUIRE_EQUAL(consumerData.f3_, true);
    BOOST_REQUIRE_EQUAL(publishedMsgs, Iterations);
    BOOST_REQUIRE_EQUAL(receivedMsgs, Iterations);
    BOOST_REQUIRE_EQUAL(publishedMsgs, receivedMsgs);

    /*
    BOOST_WARN_EQUAL(consumerData.f3_, true);
    BOOST_WARN_EQUAL(publishedMsgs, Iterations);
    BOOST_WARN_EQUAL(receivedMsgs, Iterations);
    BOOST_WARN_EQUAL(publishedMsgs, receivedMsgs);
    */

    BOOST_TEST_MESSAGE("producerData.f1_: ["
                       << std::hex << std::setw(16) << std::right << producerData.f1_
                       << "], producerData.f2_: ["
                       << std::hex << std::setw(8) << producerData.f2_
                       << "]");
    BOOST_TEST_MESSAGE("consumerData.f1_: ["
                       << std::hex << std::setw(16) << std::right << consumerData.f1_
                       << "], consumerData.f2_: ["
                       << std::hex << std::setw(8) << consumerData.f2_
                       << "]");

    BOOST_REQUIRE_BITWISE_EQUAL(producerData.f1_, consumerData.f1_);
    BOOST_REQUIRE_BITWISE_EQUAL(producerData.f2_, consumerData.f2_);
}

struct LifetimeTracked {
    static int live;
    explicit LifetimeTracked(const int v) : value(v) { ++live; }
    LifetimeTracked(const LifetimeTracked&) = delete;
    LifetimeTracked& operator=(const LifetimeTracked&) = delete;
    ~LifetimeTracked() { --live; }
    int value;
};

int LifetimeTracked::live = 0;

struct ShMemNameGuard {
    explicit ShMemNameGuard(std::string name) : name_(std::move(name)) {
        bip::shared_memory_object::remove(name_.c_str());
    }

    ~ShMemNameGuard() {
        bip::shared_memory_object::remove(name_.c_str());
    }

    ShMemNameGuard(const ShMemNameGuard&) = delete;
    ShMemNameGuard& operator=(const ShMemNameGuard&) = delete;

    const std::string& name() const noexcept { return name_; }

private:
    std::string name_;
};

template <std::size_t MessageLength>
class ProducerProbe : public ForkedMessagePipeProducer<MessageLength> {
public:
    using Base = ForkedMessagePipeProducer<MessageLength>;
    using MessagePipeBase_t = typename Base::MessagePipeBase_t;
    using MessageBody_t = typename Base::MessageBody_t;

    ProducerProbe(const LogOptions& logOptions, const std::string& name, const std::size_t capacity)
        : Base(logOptions, name, capacity) {}

    bool isValid() const noexcept {
        return this->segmentData_ != nullptr && this->segmentData_->isValid();
    }

    std::size_t capacity() const noexcept {
        return this->segmentData_->capacity_;
    }

    std::uint64_t droppedMessages() const noexcept {
        return this->segmentData_->getDroppedMessages();
    }

    bool segmentError() const noexcept {
        return this->segmentData_->hasSegmentError();
    }

    void cleanUp() {
        this->cleanUpShMemSegment();
    }

    static std::size_t segmentSize(const std::size_t capacity) {
        return MessagePipeBase_t::getSharedMemorySegmentSize(capacity);
    }

    using Base::reserveMessage;
    using Base::pushMessage;
    using Base::returnReservedMessage;
};

template <std::size_t MessageLength>
class ConsumerProbe : public ForkedMessagePipeConsumer<MessageLength> {
public:
    using Base = ForkedMessagePipeConsumer<MessageLength>;
    using MessageBody_t = typename Base::MessageBody_t;

    ConsumerProbe(const LogOptions& logOptions, const std::string& name)
        : Base(logOptions, name) {}

    bool isValid() const noexcept {
        return this->segmentData_ != nullptr && this->segmentData_->isValid();
    }

    std::size_t capacity() const noexcept {
        return this->segmentData_->capacity_;
    }

    bool forcePushFreeIndex(const std::size_t idx) {
        return this->segmentData_->freeBufferIndexCollector_.push(idx);
    }

    using Base::getMessage;
    using Base::releaseMessage;
    using Base::releaseMessageChecked;
};

template <class MessageBody>
void fillMessage(MessageBody& body, const std::size_t tid, const char* text) {
    body.tid_ = tid;
    std::snprintf(body.message_.data(), body.message_.size(), "%s", text);
}

template <std::size_t MessageLength>
class LoggerProbe : public ForkedLogger<MessageLength> {
public:
    using Base = ForkedLogger<MessageLength>;

    LoggerProbe(const LogTraits& logTraits, const ForkedLogTraits& forkedLogTraits)
        : Base(logTraits, forkedLogTraits, Defender::Common::IProcessCPUAffinityPolicyUnitSPtr_t{}) {
        // No real consumer process is spawned in these tests; mark the
        // current process as a live consumer so checkAttemptState() accepts
        // ordinary publishes.
        this->segmentData_->resetConsumer(getpid());
    }

    ~LoggerProbe() override {
        this->keepFlushProcessRunning(true);
        this->cleanUpShMemSegment();
    }

    // Deterministic failure injection: after the configured number of
    // checkAttemptState() calls the probe reports that no more attempts are
    // allowed, forcing reserve/publish failure paths.
    void setFailAfterCalls(const std::size_t calls) noexcept {
        failAfterCalls_ = calls;
        checkAttemptCalls_ = 0;
    }

    bool checkAttemptState(const std::size_t iterationCount) override {
        ++checkAttemptCalls_;
        if (failAfterCalls_ != 0 && checkAttemptCalls_ > failAfterCalls_) {
            return false;
        }
        return Base::checkAttemptState(iterationCount);
    }

private:
    std::size_t failAfterCalls_ = 0;
    std::size_t checkAttemptCalls_ = 0;
};

}  // namespace

BOOST_AUTO_TEST_SUITE(Defender_Common_UnitTest_1)

BOOST_GLOBAL_FIXTURE(Fixture);

BOOST_AUTO_TEST_CASE(test_case_1) {
    using Queue_t = QueueStd_t;

    Queue_t q(Capacity);

    BOOST_TEST_MESSAGE("Queue item size: ["
                       << sizeof(Queue_t::Type_t)
                       << "]");
    BOOST_TEST_MESSAGE("Queue element size: ["
                       << sizeof(Queue_t::Node_t)
                       << "]");
    BOOST_TEST_MESSAGE("Queue aligned element size: ["
                       << sizeof(Queue_t::AlignedNodeStorage_t)
                       << "]");
    doTest(q);
}

BOOST_AUTO_TEST_CASE(test_case_2) {
    using Queue_t = QueueShMem_t;
    ShMemRemove shMemRemove;
    const std::size_t ShMemSegmentSize = Capacity * sizeof(Queue_t::AlignedNodeStorage_t) + sizeof(Queue_t) + 1024;

    BOOST_TEST_MESSAGE("Queue item size: ["
                       << sizeof(Queue_t::Type_t)
                       << "]");
    BOOST_TEST_MESSAGE("Queue element size: ["
                       << sizeof(Queue_t::Node_t)
                       << "]");
    BOOST_TEST_MESSAGE("Queue aligned element size: ["
                       << sizeof(Queue_t::AlignedNodeStorage_t)
                       << "]");
    BOOST_TEST_MESSAGE("Size of shared memory segment to ["
                       << Capacity
                       << "] elements ["
                       << ShMemSegmentSize
                       << "]");

    bip::managed_shared_memory managedShMem(bip::create_only,
                                            ShMemRemove::SharedMemorySegmentName,
                                            ShMemSegmentSize);

    Queue_t q(Capacity, managedShMem.get_segment_manager());

    doTest(q);
}

BOOST_AUTO_TEST_CASE(test_case_3_queue_validation_and_boundaries) {
    using Queue_t = QueueStd_t;

    BOOST_CHECK_THROW(Queue_t(0), std::runtime_error);
    BOOST_CHECK_THROW(Queue_t(1), std::runtime_error);
    BOOST_CHECK_THROW(Queue_t(3), std::runtime_error);
    BOOST_CHECK_THROW(Queue_t::calculateStorageSize(0), std::runtime_error);
    BOOST_CHECK_THROW(Queue_t::calculateStorageSize(1), std::runtime_error);
    BOOST_CHECK_THROW(Queue_t::calculateStorageSize(3), std::runtime_error);

    const std::size_t tooLarge = std::size_t{1} << (std::numeric_limits<std::size_t>::digits - 1);
    BOOST_CHECK_THROW(Queue_t::validateCapacity(tooLarge), std::runtime_error);
    BOOST_CHECK_EQUAL(Queue_t::calculateStorageSize(2),
                      sizeof(Queue_t) + 2 * sizeof(Queue_t::AlignedNodeStorage_t));

    Queue_t q(2);
    BOOST_CHECK(q.isValid(2));
    BOOST_CHECK(!q.isValid(4));

    QueueValue first{1, 11, false};
    QueueValue second{2, 22, true};
    QueueValue out{0, 0, false};

    BOOST_CHECK(!q.pop(out));
    BOOST_REQUIRE(q.push(first));
    BOOST_REQUIRE(q.push(second));
    BOOST_CHECK(!q.push(QueueValue{3, 33, false}));
    BOOST_REQUIRE(q.pop(out));
    BOOST_CHECK_EQUAL(out.f1_, first.f1_);
    BOOST_CHECK_EQUAL(out.f2_, first.f2_);
    BOOST_CHECK_EQUAL(out.f3_, first.f3_);
    BOOST_REQUIRE(q.pop(out));
    BOOST_CHECK_EQUAL(out.f1_, second.f1_);
    BOOST_CHECK_EQUAL(out.f2_, second.f2_);
    BOOST_CHECK_EQUAL(out.f3_, second.f3_);
    BOOST_CHECK(!q.pop(out));

    for (std::size_t i = 0; i < 64; ++i) {
        QueueValue v{i, static_cast<std::uint32_t>(i), (i == 63)};
        BOOST_REQUIRE(q.push(v));
        BOOST_REQUIRE(q.pop(out));
        BOOST_CHECK_EQUAL(out.f1_, v.f1_);
        BOOST_CHECK_EQUAL(out.f2_, v.f2_);
        BOOST_CHECK_EQUAL(out.f3_, v.f3_);
    }
}

BOOST_AUTO_TEST_CASE(test_case_4_aligned_storage_lifetime) {
    AlignedStorage<LifetimeTracked> storage;

    auto& obj = storage.construct(42);
    BOOST_CHECK_EQUAL(obj.value, 42);
    BOOST_CHECK_EQUAL(LifetimeTracked::live, 1);
    storage.destroy();
    BOOST_CHECK_EQUAL(LifetimeTracked::live, 0);
}

BOOST_AUTO_TEST_CASE(test_case_5_shared_segment_attach_and_lifetime) {
    const std::string baseName = std::format("SH-MEM-UnitTest-1-pipe-{}", getpid());

    {
        const ShMemNameGuard guard(baseName + "-create");
        const auto& name = guard.name();

        BOOST_CHECK_THROW((ProducerProbe<128>(LogOptions{}, name, 3)), std::runtime_error);
        BOOST_CHECK(access(("/dev/shm/" + name).c_str(), F_OK) != 0);

        ProducerProbe<128> producer(LogOptions{}, name, 8);
        BOOST_REQUIRE(producer.isValid());
        BOOST_CHECK_EQUAL(producer.capacity(), 8u);
        BOOST_CHECK_EQUAL(access(("/dev/shm/" + name).c_str(), F_OK), 0);
        BOOST_CHECK(producer.segmentSize(8) > 0);

        producer.cleanUp();
        BOOST_CHECK(access(("/dev/shm/" + name).c_str(), F_OK) != 0);
        BOOST_CHECK(!bip::shared_memory_object::remove(name.c_str()));
    }

    {
        const ShMemNameGuard guard(baseName + "-attach");
        const auto& name = guard.name();

        ProducerProbe<128> producer(LogOptions{}, name, 8);
        BOOST_REQUIRE(producer.isValid());
        ConsumerProbe<128> consumer(LogOptions{}, name);
        BOOST_REQUIRE(consumer.isValid());
        BOOST_CHECK_EQUAL(consumer.capacity(), 8u);

        ProducerProbe<128>::MessageBody_t* reserved = nullptr;
        BOOST_REQUIRE(producer.reserveMessage(reserved, false));
        BOOST_REQUIRE(reserved != nullptr);
        BOOST_CHECK_LT(reserved->msgIdx_, 8u);
        fillMessage(*reserved, 0x1234, "p0.1 message one");
        BOOST_REQUIRE(producer.pushMessage(*reserved, false));

        ConsumerProbe<128>::MessageBody_t* received = nullptr;
        BOOST_REQUIRE(consumer.getMessage(received, false));
        BOOST_REQUIRE(received != nullptr);
        BOOST_CHECK_EQUAL(received->msgIdx_, reserved->msgIdx_);
        BOOST_CHECK_EQUAL(received->tid_, 0x1234u);
        BOOST_CHECK_EQUAL(std::string(received->message_.data()), "p0.1 message one");
        BOOST_REQUIRE(consumer.releaseMessage(*received, false));

        BOOST_REQUIRE(producer.reserveMessage(reserved, false));
        BOOST_REQUIRE(reserved != nullptr);
        fillMessage(*reserved, 0x5678, "p0.1 message two");
        std::function<bool(std::size_t)> allow = [](const std::size_t attempt) {
            return attempt < 32;
        };
        BOOST_REQUIRE(producer.pushMessage(*reserved, allow));

        received = nullptr;
        BOOST_REQUIRE(consumer.getMessage(received, allow));
        BOOST_REQUIRE(received != nullptr);
        BOOST_CHECK_EQUAL(received->tid_, 0x5678u);
        BOOST_CHECK_EQUAL(std::string(received->message_.data()), "p0.1 message two");
        BOOST_REQUIRE(consumer.releaseMessage(*received, allow));

        BOOST_REQUIRE(producer.reserveMessage(reserved, false));
        BOOST_REQUIRE(reserved != nullptr);
        BOOST_REQUIRE(producer.reserveMessage(reserved, false));
        BOOST_REQUIRE(reserved != nullptr);
    }

    {
        const ShMemNameGuard guard(baseName + "-missing");
        const auto& name = guard.name();

        {
            bip::managed_shared_memory raw(bip::create_only, name.c_str(), 16 * 1024);
            BOOST_CHECK(raw.get_segment_manager() != nullptr);
        }
        BOOST_CHECK_THROW((ConsumerProbe<128>(LogOptions{}, name)), std::runtime_error);
    }

    {
        const ShMemNameGuard guard(baseName + "-mismatch");
        const auto& name = guard.name();

        ProducerProbe<128> producer(LogOptions{}, name, 8);
        BOOST_REQUIRE(producer.isValid());
        BOOST_CHECK_THROW((ConsumerProbe<64>(LogOptions{}, name)), std::runtime_error);
    }
}

BOOST_AUTO_TEST_CASE(test_case_6_signal_overloads_use_normal_path) {
    const std::string name = std::format("SH-MEM-UnitTest-1-signal-{}", getpid());
    const ShMemNameGuard guard(name);

    LogTraits logTraits("unit-test-1", LogPriority::Debug, LogOptions{});
    ForkedLogTraits forkedLogTraits("localhost", name);
    forkedLogTraits.messageQueueSize_ = 64;

    LoggerProbe<128> logger(logTraits, forkedLogTraits);
    ConsumerProbe<128> consumer(LogOptions{}, name);
    BOOST_REQUIRE(consumer.isValid());

    auto expectNext = [&consumer](const LogPriority priority,
                                  const tid_t tid,
                                  const std::string& text) {
        ConsumerProbe<128>::MessageBody_t* received = nullptr;
        BOOST_REQUIRE(consumer.getMessage(received, false));
        BOOST_REQUIRE(received != nullptr);
        BOOST_CHECK_EQUAL(static_cast<std::size_t>(received->logPriority_),
                          static_cast<std::size_t>(priority));
        BOOST_CHECK_EQUAL(received->tid_, tid);
        BOOST_CHECK_EQUAL(std::string(received->message_.data()), text);
        BOOST_REQUIRE(consumer.releaseMessage(*received, false));
    };

    for (std::size_t i = 0; i < 16; ++i) {
        const tid_t tid = static_cast<tid_t>(0x1000 + i);

        logger.info("normal info [%zu]", i);
        expectNext(LogPriority::Info, TIDUnknown, std::format("normal info [{}]", i));

        logger.info(SIGTERM, "signal info [%zu]", i);
        expectNext(LogPriority::Info, TIDUnknown, std::format("signal info [{}]", i));

        logger.warn(SIGTERM, "signal warn [%zu]", i);
        expectNext(LogPriority::Warn, TIDUnknown, std::format("signal warn [{}]", i));

        logger.infot(tid, "normal infot [%zu]", i);
        expectNext(LogPriority::Info, tid, std::format("normal infot [{}]", i));

        logger.infot(tid, SIGTERM, "signal infot [%zu]", i);
        expectNext(LogPriority::Info, tid, std::format("signal infot [{}]", i));

        logger.emergt(tid, SIGTERM, "signal emergt [%zu]", i);
        expectNext(LogPriority::Emerg, tid, std::format("signal emergt [{}]", i));
    }

    ConsumerProbe<128>::MessageBody_t* extra = nullptr;
    BOOST_CHECK(!consumer.getMessage(extra, false));
}

BOOST_AUTO_TEST_CASE(test_case_7_signal_overloads_multithreaded) {
    const std::string name = std::format("SH-MEM-UnitTest-1-signal-mt-{}", getpid());
    const ShMemNameGuard guard(name);

    LogTraits logTraits("unit-test-1", LogPriority::Debug, LogOptions{});
    ForkedLogTraits forkedLogTraits("localhost", name);
    forkedLogTraits.messageQueueSize_ = 1024;

    LoggerProbe<128> logger(logTraits, forkedLogTraits);
    ConsumerProbe<128> consumer(LogOptions{}, name);
    BOOST_REQUIRE(consumer.isValid());

    constexpr std::size_t ProducerCount = 4;
    constexpr std::size_t PerProducer = 64;
    const std::size_t expected = ProducerCount * PerProducer * 3;

    std::vector<std::jthread> producers;
    producers.reserve(ProducerCount);
    for (std::size_t p = 0; p < ProducerCount; ++p) {
        producers.emplace_back([&logger, p]() {
            const tid_t tid = static_cast<tid_t>(0x2000 + p);
            for (std::size_t i = 0; i < PerProducer; ++i) {
                logger.infot(tid, "mt normal [%zu][%zu]", p, i);
                logger.infot(tid, SIGTERM, "mt signal [%zu][%zu]", p, i);
                logger.infot(tid, SIGUSR1, "mt signal usr1 [%zu][%zu]", p, i);
            }
        });
    }
    for (auto& th : producers) {
        th.join();
    }
    producers.clear();

    std::set<std::string> seen;
    for (std::size_t n = 0; n < expected; ++n) {
        ConsumerProbe<128>::MessageBody_t* received = nullptr;
        BOOST_REQUIRE(consumer.getMessage(received, false));
        BOOST_REQUIRE(received != nullptr);
        BOOST_CHECK_EQUAL(static_cast<std::size_t>(received->logPriority_),
                          static_cast<std::size_t>(LogPriority::Info));
        const std::string text(received->message_.data());
        BOOST_CHECK(seen.insert(text).second);
        BOOST_REQUIRE(consumer.releaseMessage(*received, false));
    }
    BOOST_CHECK_EQUAL(seen.size(), expected);

    ConsumerProbe<128>::MessageBody_t* extra = nullptr;
    BOOST_CHECK(!consumer.getMessage(extra, false));
}

BOOST_AUTO_TEST_CASE(test_case_8_publish_failure_returns_slot) {
    const std::string name = std::format("SH-MEM-UnitTest-1-publish-fail-{}", getpid());
    const ShMemNameGuard guard(name);

    LogTraits logTraits("unit-test-1", LogPriority::Debug, LogOptions{});
    ForkedLogTraits forkedLogTraits("localhost", name);
    forkedLogTraits.messageQueueSize_ = 4;

    LoggerProbe<128> logger(logTraits, forkedLogTraits);
    ConsumerProbe<128> consumer(LogOptions{}, name);
    BOOST_REQUIRE(consumer.isValid());
    BOOST_CHECK_EQUAL(logger.droppedMessages(), 0u);
    BOOST_CHECK(!logger.segmentError());

    // Initial check (call 1) and reserve attempt (call 2) pass; the publish
    // attempt (call 3) is rejected by the probe.
    logger.setFailAfterCalls(2);
    logger.info("publish failure");
    BOOST_CHECK_EQUAL(logger.droppedMessages(), 1u);
    BOOST_CHECK(!logger.segmentError());
    BOOST_CHECK(!logger.silent());

    ConsumerProbe<128>::MessageBody_t* received = nullptr;
    BOOST_CHECK(!consumer.getMessage(received, false));

    // The reserved slot has been returned and can be reused for full capacity.
    logger.setFailAfterCalls(0);
    for (std::size_t i = 0; i < 4; ++i) {
        logger.info("after return [%zu]", i);
    }
    BOOST_CHECK_EQUAL(logger.droppedMessages(), 1u);
    BOOST_CHECK(!logger.segmentError());

    std::set<std::string> seen;
    for (std::size_t i = 0; i < 4; ++i) {
        ConsumerProbe<128>::MessageBody_t* msg = nullptr;
        BOOST_REQUIRE(consumer.getMessage(msg, false));
        BOOST_REQUIRE(msg != nullptr);
        BOOST_CHECK(seen.insert(msg->message_.data()).second);
        BOOST_REQUIRE(consumer.releaseMessage(*msg, false));
    }
    BOOST_CHECK_EQUAL(seen.size(), 4u);
    BOOST_CHECK(seen.count("publish failure") == 0u);
    ConsumerProbe<128>::MessageBody_t* extra = nullptr;
    BOOST_CHECK(!consumer.getMessage(extra, false));
}

BOOST_AUTO_TEST_CASE(test_case_9_consumer_release_failure_marks_segment_error) {
    const std::string name = std::format("SH-MEM-UnitTest-1-release-fail-{}", getpid());
    const ShMemNameGuard guard(name);

    LogTraits logTraits("unit-test-1", LogPriority::Debug, LogOptions{});
    ForkedLogTraits forkedLogTraits("localhost", name);
    forkedLogTraits.messageQueueSize_ = 4;

    LoggerProbe<128> logger(logTraits, forkedLogTraits);
    ConsumerProbe<128> consumer(LogOptions{}, name);
    BOOST_REQUIRE(consumer.isValid());

    logger.info("ok message");
    ConsumerProbe<128>::MessageBody_t* received = nullptr;
    BOOST_REQUIRE(consumer.getMessage(received, false));
    BOOST_REQUIRE(received != nullptr);
    BOOST_CHECK(consumer.releaseMessageChecked(*received));
    BOOST_CHECK_EQUAL(logger.droppedMessages(), 0u);
    BOOST_CHECK(!logger.segmentError());

    logger.info("held message");
    received = nullptr;
    BOOST_REQUIRE(consumer.getMessage(received, false));
    BOOST_REQUIRE(received != nullptr);
    const std::size_t heldIdx = received->msgIdx_;
    for (std::size_t i = 0; i < 3; ++i) {
        logger.info("filler [%zu]", i);
    }

    // Corrupt the free queue: fill it completely with duplicates of the
    // consumer-held slot so release must fail.
    for (std::size_t i = 0; i < 4; ++i) {
        BOOST_REQUIRE(consumer.forcePushFreeIndex(heldIdx));
    }
    BOOST_CHECK(!consumer.releaseMessageChecked(*received));
    BOOST_CHECK_EQUAL(logger.droppedMessages(), 1u);
    BOOST_CHECK(logger.segmentError());

    // Once the segment is marked broken, the logger degrades to silent mode.
    logger.info("after segment error");
    BOOST_CHECK(logger.silent());
    BOOST_CHECK_EQUAL(logger.droppedMessages(), 1u);
}

BOOST_AUTO_TEST_CASE(test_case_10_reserve_failure_and_full_capacity_reuse) {
    const std::string name = std::format("SH-MEM-UnitTest-1-reserve-fail-{}", getpid());
    const ShMemNameGuard guard(name);

    LogTraits logTraits("unit-test-1", LogPriority::Debug, LogOptions{});
    ForkedLogTraits forkedLogTraits("localhost", name);
    forkedLogTraits.messageQueueSize_ = 4;

    LoggerProbe<128> logger(logTraits, forkedLogTraits);
    ConsumerProbe<128> consumer(LogOptions{}, name);
    BOOST_REQUIRE(consumer.isValid());

    for (std::size_t i = 0; i < 4; ++i) {
        logger.info("fill [%zu]", i);
    }
    BOOST_CHECK_EQUAL(logger.droppedMessages(), 0u);

    // Initial check (call 1), two failed reserve attempts (calls 2 and 3),
    // then the probe rejects further attempts (call 4).
    logger.setFailAfterCalls(3);
    logger.info("must drop");
    BOOST_CHECK_EQUAL(logger.droppedMessages(), 1u);
    BOOST_CHECK(!logger.segmentError());
    BOOST_CHECK(!logger.silent());

    logger.setFailAfterCalls(0);
    std::set<std::string> seen;
    for (std::size_t i = 0; i < 4; ++i) {
        ConsumerProbe<128>::MessageBody_t* msg = nullptr;
        BOOST_REQUIRE(consumer.getMessage(msg, false));
        BOOST_REQUIRE(msg != nullptr);
        BOOST_CHECK(seen.insert(msg->message_.data()).second);
        BOOST_REQUIRE(consumer.releaseMessage(*msg, false));
    }
    BOOST_CHECK_EQUAL(seen.size(), 4u);
    BOOST_CHECK(seen.count("must drop") == 0u);

    // All slots are reusable after drain.
    for (std::size_t i = 0; i < 4; ++i) {
        logger.info("second [%zu]", i);
    }
    BOOST_CHECK_EQUAL(logger.droppedMessages(), 1u);
    BOOST_CHECK(!logger.segmentError());
    for (std::size_t i = 0; i < 4; ++i) {
        ConsumerProbe<128>::MessageBody_t* msg = nullptr;
        BOOST_REQUIRE(consumer.getMessage(msg, false));
        BOOST_REQUIRE(msg != nullptr);
        BOOST_REQUIRE(consumer.releaseMessage(*msg, false));
    }
}

BOOST_AUTO_TEST_CASE(test_case_11_return_reserved_slot_failure_marks_error) {
    const std::string name = std::format("SH-MEM-UnitTest-1-return-fail-{}", getpid());
    const ShMemNameGuard guard(name);

    ProducerProbe<128> producer(LogOptions{}, name, 4);
    BOOST_REQUIRE(producer.isValid());
    ConsumerProbe<128> consumer(LogOptions{}, name);
    BOOST_REQUIRE(consumer.isValid());

    ProducerProbe<128>::MessageBody_t* reserved = nullptr;
    BOOST_REQUIRE(producer.reserveMessage(reserved, false));
    BOOST_REQUIRE(reserved != nullptr);

    // Free queue had 3 free slots; add a duplicate of the reserved slot to
    // fill it completely, so returning the reserved slot must fail.
    BOOST_REQUIRE(consumer.forcePushFreeIndex(reserved->msgIdx_));
    BOOST_CHECK(!producer.returnReservedMessage(*reserved));
    BOOST_CHECK(producer.segmentError());
}

BOOST_AUTO_TEST_SUITE_END()
