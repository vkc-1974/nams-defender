// File		:UnitTest-1.cpp
// Author	:Victor Kovalevich
// Created	:Tue Oct 27 22:57:39 +03 2020
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include "Defender/Common/MPMCBoundedQueue.h"
#include <boost/lexical_cast.hpp>
#include <boost/test/unit_test.hpp>
#include <boost/interprocess/managed_shared_memory.hpp>
#include <functional>
#include <thread>
#include <random>
#include <iomanip>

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

using QueueStd_t = Defender::Common::MPMCBoundedQueue2<QueueValue>;
using QueueShMem_t = Defender::Common::MPMCBoundedQueue2<QueueValue,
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

template <class Queue_t> void
doTest(Queue_t& q) {
    typename Queue_t::Type_t producerData({0, 0, false});
    typename Queue_t::Type_t consumerData({0, 0, false});
    std::size_t publishedMsgs = 0;
    std::size_t receivedMsgs = 0;

    std::random_device gen;
    std::uniform_int_distribution<std::uint64_t> d64(0, ~0);
    std::uniform_int_distribution<std::uint32_t> d32(0, ~0);

    BOOST_TEST_MESSAGE("Start consumer thread running");

    size_t lastIterationAttempts = 0;

    std::jthread conThread(consumer<Queue_t>,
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

            if ((res = q.push(typename Queue_t::Type_t({v64, v32, last}))) == true) {
                break;
            }

            if (attempts-- == 0 && sleepAttepts--) {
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

BOOST_AUTO_TEST_SUITE_END()
