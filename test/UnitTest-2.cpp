// File	    :UnitTest-2.cpp
// Author   :Victor Kovalevich
// Created  :Thu Nov  5 12:10:51 +03 2020
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include "Defender/Common/MPMCBoundedQueue.h"
#include <boost/lexical_cast.hpp>
#include <boost/test/unit_test.hpp>
#include <boost/interprocess/managed_shared_memory.hpp>
#include <unordered_map>
#include <functional>
#include <thread>
#include <vector>
#include <random>
#include <iomanip>

using namespace Defender;
using namespace Defender::Common;

namespace bip = boost::interprocess;

namespace {
const std::chrono::nanoseconds testNanoseconds(10);

using tid_t = std::size_t;

struct QueueValue {
    QueueValue()
        : pid_(0),
          tid_(0),
          f1_(0),
          f2_(0),
          f3_(false) {
    }

    QueueValue(const pid_t pid,
               const tid_t tid,
               const std::uint64_t f1,
               const std::uint32_t f2,
               const bool f3)
        : pid_(pid),
          tid_(tid),
          f1_(f1),
          f2_(f2),
          f3_(f3) {
    }

    QueueValue(const QueueValue&) = default;
    QueueValue(QueueValue&&) = default;
    QueueValue&
    operator=(const QueueValue&) = default;

    pid_t pid_;
    tid_t tid_;
    std::uint64_t f1_;
    std::uint32_t f2_;
    bool f3_;
};

using QueueValuCountPair_t = std::pair<QueueValue, std::size_t>;
using QueueValuCountPairVector_t = std::vector<QueueValuCountPair_t>;
using ResultMap_t = std::unordered_map<tid_t, QueueValuCountPair_t>;

using AlignedNodeStorage_t = AlignedMPMCBQueueNodeStraights<QueueValue>::AlignedNodeStorage_t;
using ShMemQueueAllocator = bip::allocator<AlignedNodeStorage_t,
                                           bip::managed_shared_memory::segment_manager>;

using QueueStd_t = Defender::Common::MPMCBoundedQueue2<QueueValue>;
using QueueShMem_t = Defender::Common::MPMCBoundedQueue2<QueueValue, ShMemQueueAllocator>;

using ThreadVector_t = std::vector<std::jthread>;

const std::size_t Capacity = 32 * 1024;
const std::size_t Iterations = 16 * 4 * Capacity + 17731;
const std::size_t ProducerNumber = 8;

class Fixture {
public:
    inline Fixture() {
    }
};

tid_t getTid() {
    return std::hash<std::thread::id>()(std::this_thread::get_id());
}

using RandonFunc64 = std::function<std::uint64_t()>;
using RandonFunc32 = std::function<std::uint32_t()>;

template <class Queue> void
producer(Queue& q,
         const std::size_t iterations,
         QueueValuCountPair_t* res,
         const RandonFunc64& randonFunc64,
         const RandonFunc32& randonFunc32) {
    pid_t pid = getpid();
    tid_t tid = getTid();

    res->first = QueueValuCountPair_t::first_type({pid, tid, 0, 0, false});
    res->second = 0;

    for (std::size_t idx = 0; idx < iterations; idx++) {
        bool last = (idx + 1 == iterations);

        typename Queue::Type_t v(pid, tid, randonFunc64(), randonFunc32(), last);

        while (q.push(v) == false) {
        }

        res->first.f1_ ^= v.f1_;
        res->first.f2_ ^= v.f2_;
        res->second++;

        if ((res->first.f3_ = v.f3_) == true) {
            return;
        }
    }
}

template <class Queue> void
consumer(Queue& q,
         ResultMap_t& resMap,
         std::size_t& receivedCount,
         bool& error) {
    receivedCount = 0;

    while (true) {
        typename Queue::Type_t v({0, 0, 0, 0, false});

        while (q.pop(v) == false) {
        }

        receivedCount++;

        ResultMap_t::iterator it = resMap.find(v.tid_);

        if (it == resMap.end()) {
            auto res = resMap.emplace(v.tid_,
                                      ResultMap_t::mapped_type({v.pid_,
                                                                v.tid_,
                                                                0,
                                                                0,
                                                                false},
                                                               0));
            it = res.first;
        }

        it->second.second++;
        it->second.first.f1_ ^= v.f1_;
        it->second.first.f2_ ^= v.f2_;

        if ((it->second.first.f3_ = v.f3_) == true) {
            BOOST_TEST_MESSAGE("Finalizing message ["
                               << it->second.second
                               << "] from ["
                               << v.pid_ << "/" << v.tid_
                               << "] has been received");

            bool stop = true;
            for (const auto& p: resMap) {
                if (p.second.first.f3_ == false) {
                    stop = false;
                    break;
                }
            }
            if (stop) {
                BOOST_TEST_MESSAGE("Posting of messages has complteted at ["
                                   << receivedCount
                                   << "]");
                error = false;
                return;
            }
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

const char* ShMemRemove::SharedMemorySegmentName = "SH-MEM-UnitTest-2";

template <class Queue_t> void
doTest(Queue_t& q) {
    ResultMap_t resMap;
    ThreadVector_t threads(1 + ProducerNumber);
    std::size_t receivedCount = 0;
    bool rError = false;
    typename Queue_t::Type_t sentRes;
    QueueValuCountPairVector_t producerData(ProducerNumber);

    std::random_device gen;
    std::uniform_int_distribution<std::uint64_t> d64(0, ~0);
    std::uniform_int_distribution<std::uint32_t> d32(0, ~0);

    BOOST_TEST_MESSAGE("Start consumer thread running");

    threads[0] = ThreadVector_t::value_type(consumer<Queue_t>,
                                            std::ref(q),
                                            std::ref(resMap),
                                            std::ref(receivedCount),
                                            std::ref(rError));

    BOOST_TEST_MESSAGE("Start ["
                       << ProducerNumber
                       << "] producer thread(s) running");

    for (std::size_t idx = 0; idx < ProducerNumber; idx++) {
        BOOST_TEST_MESSAGE("Start producer thread ["
                           << idx
                           << "] running");

        threads[1 + idx] = ThreadVector_t::value_type(
            producer<Queue_t>,
            std::ref(q),
            Iterations,
            &producerData[idx],
            [&]() { return d64(gen); },
            [&]() { return d32(gen); });
    }

    for (auto& th: threads) {
        th.join();
    }

    BOOST_TEST_MESSAGE("Producer/Consumer threads have stopped running");

    for (std::size_t idx = 0; idx < ProducerNumber; idx++) {
        const auto& pData = producerData[idx];
        const auto& pid = pData.first.pid_;
        const auto& tid = pData.first.tid_;

        const auto& rData = resMap[tid];

        BOOST_TEST_MESSAGE("Check posted data by ["
                           << idx
                           << "] producer ["
                           << pid << "/" << tid
                           << "]");

        BOOST_CHECK_EQUAL(pData.second, rData.second);
        BOOST_TEST_MESSAGE("pData.first.f1_: ["
                           << std::hex << std::setw(16) << std::right << pData.first.f1_
                           << "], pData.first.f2_: ["
                           << std::hex << std::setw(8) << pData.first.f2_
                           << "]");
        BOOST_TEST_MESSAGE("rData.first.f1_: ["
                           << std::hex << std::setw(16) << std::right << rData.first.f1_
                           << "], rData.first.f2_: ["
                           << std::hex << std::setw(8) << rData.first.f2_
                           << "]");
        BOOST_CHECK_EQUAL(pData.first.f1_, rData.first.f1_);
        BOOST_CHECK_EQUAL(pData.first.f2_, rData.first.f2_);
        BOOST_CHECK_EQUAL(pData.first.f3_, true);
        BOOST_CHECK_EQUAL(rData.first.f3_, true);
        BOOST_CHECK_EQUAL(pData.first.f3_, rData.first.f3_);
    }
}

}  // namespace

BOOST_AUTO_TEST_SUITE(Defender_Common_UnitTest_2)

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
    using QueueShMemAllocator_t = bip::allocator<Queue_t, bip::managed_shared_memory::segment_manager>;

    ShMemRemove shMemRemove;
    ///// const std::size_t ShMemSegmentSize = Defender::Common::calculateQueueSize<Queue_t>(Capacity) + 1024;
    constexpr std::size_t ShMemSegmentSize = Queue_t::calculateStorageSize(Capacity) + 1024;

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
                       << "] elements: ["
                       << ShMemSegmentSize
                       << "]");

    bip::managed_shared_memory managedShMem(bip::create_only,
                                            ShMemRemove::SharedMemorySegmentName,
                                            ShMemSegmentSize);

    QueueShMemAllocator_t qAllocator(managedShMem.get_segment_manager());

    QueueShMemAllocator_t::pointer qStorage = qAllocator.allocate(1);

    Queue_t* q = new (&qStorage[0]) Queue_t(Capacity, managedShMem.get_segment_manager());

    doTest(*q);
}

BOOST_AUTO_TEST_SUITE_END()
