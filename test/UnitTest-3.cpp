// File		:UnitTest-3.cpp
// Author	:Victor Kovalevich
// Created	:Thu Nov  5 18:48:07 2020
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include "Defender/Common/MPMCBoundedQueue.h"
#include <boost/lexical_cast.hpp>
#include <boost/test/unit_test.hpp>
#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/functional.hpp>
#include <boost/functional/hash.hpp>
#include <unordered_map>
#include <functional>
#include <vector>
#include <random>
#include <iomanip>
#include <set>
#include <algorithm>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

using namespace Defender;
using namespace Defender::Common;

namespace bip = boost::interprocess;

namespace {
const std::chrono::nanoseconds testNanoseconds(10);
const std::size_t TxtMessageSize = 128;

struct QueueValue {
    using Txt_t = char[TxtMessageSize];

    QueueValue()
        : pid_(0),
          f1_(0),
          f2_(0),
          f3_(false) {
        memset(reinterpret_cast<void*>(f4_), 0, sizeof(f4_));
    }

    QueueValue(const pid_t pid,
               const std::uint64_t f1,
               const std::uint32_t f2,
               const bool f3)
        : pid_(pid),
          f1_(f1),
          f2_(f2),
          f3_(f3) {
        memset(reinterpret_cast<void*>(f4_), 0, sizeof(f4_));
    }

    QueueValue(const pid_t pid,
               const std::uint64_t f1,
               const std::uint32_t f2,
               const bool f3,
               const std::string& f4)
        : pid_(pid),
          f1_(f1),
          f2_(f2),
          f3_(f3) {
        std::size_t l = std::min(f4.length(), sizeof(f4_));

        memcpy(reinterpret_cast<void*>(f4_),
               reinterpret_cast<const void*>(f4.c_str()),
               l);

        if (l < sizeof(f4_)) {
            memset(reinterpret_cast<void*>(f4_ + l), 0, sizeof(f4_) - l);
        }
    }

    QueueValue(const QueueValue&) = default;
    QueueValue(QueueValue&&) = default;
    QueueValue&
    operator=(const QueueValue&) = default;

    std::size_t
    hash_combine(std::size_t& seed) {
        boost::hash_combine(seed, pid_);
        boost::hash_combine(seed, f1_);
        boost::hash_combine(seed, f2_);
        boost::hash_combine(seed, f3_);
        boost::hash_range(seed, f4_, f4_ + TxtMessageSize);

        return seed;
    }

    pid_t pid_;
    std::uint64_t f1_;
    std::uint32_t f2_;
    bool f3_;
    Txt_t f4_;
};

struct ShMemTestSegmentData {
    std::size_t postedMsgNum_;
    std::size_t postedDataHash_;
};

using ShMemTestSegmentDataAlignedStorage_t = Defender::Common::AlignedStorage<ShMemTestSegmentData>;
using ShMemSegmentManager = bip::managed_shared_memory::segment_manager;
using ShMemTestSegmentDataAllocator_t = bip::allocator<ShMemTestSegmentData, ShMemSegmentManager>;

using ResultMap_t = std::unordered_map<pid_t, std::pair<ShMemTestSegmentData, std::size_t>>;

using AlignedNodeStorage_t = AlignedMPMCBQueueNodeStraights<QueueValue>::AlignedNodeStorage_t;
using ShMemQueueAllocator = bip::allocator<AlignedNodeStorage_t,
                                           bip::managed_shared_memory::segment_manager>;

using QueueShMem_t = Defender::Common::MPMCBoundedQueue2<QueueValue, ShMemQueueAllocator>;
using Queue_t = QueueShMem_t;
using QueueShMemAllocator_t = bip::allocator<Queue_t, ShMemSegmentManager>;

using ProcessSet_t = std::set<pid_t>;

const std::size_t Capacity = 32 * 1024;
const std::size_t Iterations = 128 * Capacity + 17731;
const std::size_t ProducerNumber = 5;

struct ShMemRemove {
    static const char* SharedMemorySegmentName;

    ShMemRemove() {
        bip::shared_memory_object::remove(SharedMemorySegmentName);
    }

    ~ShMemRemove() {
        bip::shared_memory_object::remove(SharedMemorySegmentName);
    }
};

const char* ShMemRemove::SharedMemorySegmentName = "SH-MEM-UnitTest-3";

class Fixture {
public:
    inline Fixture() {
    }
};
int producer(Queue_t* q,
             const std::size_t iterations,
             ShMemTestSegmentData& postedData) {
    pid_t pid = getpid();

    BOOST_TEST_MESSAGE("Producer ["
                       << pid
                       << "] starts posting messages ["
                       << iterations
                       << "]");

    std::random_device gen;
    std::uniform_int_distribution<std::uint64_t> d64(0, ~0);
    std::uniform_int_distribution<std::uint32_t> d32(0, ~0);
    std::uniform_int_distribution<char> c8(' ', '~');

    for (std::size_t idx = 0; idx < iterations; idx++) {
        bool last = (idx + 1 == iterations);
        typename Queue_t::Type_t v(pid, d64(gen), d32(gen), last);
        char c = c8(gen);
        std::for_each(v.f4_,
                      v.f4_ + TxtMessageSize,
                      [=](char& o) { o = c; });

        while (q->push(v) == false) {
        }

        postedData.postedMsgNum_++;
        postedData.postedDataHash_ = v.hash_combine(postedData.postedDataHash_);

        // BOOST_TEST_MESSAGE("Posted message ["
        //                    << postedData.postedMsgNum_
        //                    << "] from ["
        //                    << v.pid_
        //                    << "] producer");
    }

    return 0;
}

bool consumer(Queue_t* q,
              ResultMap_t& resultMap,
              std::size_t& receivedCount,
              ProcessSet_t& children) {
    while (children.empty() == false) {
        typename Queue_t::Type_t v;

        while (q->pop(v) == false) {
        }

        receivedCount++;

        // BOOST_TEST_MESSAGE("Received message ["
        //                    << receivedCount
        //                    << "] from ["
        //                    << v.pid_
        //                    << "] producer");

        ResultMap_t::iterator it = resultMap.find(v.pid_);

        if (it == resultMap.end()) {
            BOOST_TEST_MESSAGE("ERROR: unexpected message sent from ["
                               << v.pid_
                               << "] producer");
            BOOST_FAIL("Unexpected message received");
            return false;
        }

        it->second.first.postedMsgNum_++;
        it->second.first.postedDataHash_ = v.hash_combine(it->second.first.postedDataHash_);

        if (v.f3_ == true) {
            BOOST_TEST_MESSAGE("Finalizing message ["
                               << it->second.first.postedMsgNum_
                               << "] from ["
                               << v.pid_ << "/" << it->second.second
                               << "] has been received");
            children.erase(v.pid_);
        }
    }

    BOOST_TEST_MESSAGE("["
                       << receivedCount
                       << "] posted messages have been received");
    return true;
}

}  // namespace

BOOST_AUTO_TEST_SUITE(Defender_Common_UnitTest_3)

BOOST_GLOBAL_FIXTURE(Fixture);

BOOST_AUTO_TEST_CASE(test_case_1) {
    ShMemRemove shMemRemove;
    ProcessSet_t children;
    ProcessSet_t childrenRun;
    ResultMap_t resMap;
    std::size_t receivedCount = 0;

    ///// const std::size_t ShMemSegmentSize = Defender::Common::calculateQueueSize<Queue_t>(Capacity) +
    /////     sizeof(std::aligned_storage<sizeof(ShMemTestSegmentData), std::alignment_of<ShMemTestSegmentData>::value>::type) * ProducerNumber +
    /////     1024;
    constexpr std::size_t ShMemSegmentSize = Queue_t::calculateStorageSize(Capacity) +
        sizeof(ShMemTestSegmentDataAlignedStorage_t) * ProducerNumber +
        1024;

    BOOST_TEST_MESSAGE("Queue item size: ["
                       << sizeof(Queue_t::Type_t)
                       << "]");
    BOOST_TEST_MESSAGE("Queue element size: ["
                       << sizeof(Queue_t::Node_t)
                       << "]");
    BOOST_TEST_MESSAGE("Queue aligned element size: ["
                       << sizeof(Queue_t::AlignedNodeStorage_t)
                       << "]");
    BOOST_TEST_MESSAGE("Size of shared memory segment allocated ["
                       << ShMemSegmentSize
                       << "]");

    bip::managed_shared_memory managedShMem(bip::create_only,
                                            ShMemRemove::SharedMemorySegmentName,
                                            ShMemSegmentSize);

    QueueShMemAllocator_t qAllocator(managedShMem.get_segment_manager());
    ShMemTestSegmentDataAllocator_t allocator(managedShMem.get_segment_manager());

    QueueShMemAllocator_t::pointer qStorage = qAllocator.allocate(1);
    ShMemTestSegmentDataAllocator_t::pointer postedData = allocator.allocate(ProducerNumber);

    Queue_t* q = new (&qStorage[0]) Queue_t(Capacity, managedShMem.get_segment_manager());

    std::for_each(postedData,
                  postedData + ProducerNumber,
                  [](ShMemTestSegmentDataAllocator_t::value_type& o) { o.postedMsgNum_ = 0; o.postedDataHash_ = 0; });

    for (std::size_t idx = 0; idx < ProducerNumber; idx++) {
        pid_t child = -1;

        BOOST_TEST_MESSAGE("Spawn ["
                           << idx
                           << "] child process (producer)");

        if ((child = fork()) < 0) {
            BOOST_TEST_MESSAGE("ERROR: unable to spawn ["
                               << idx
                               << "] producer child process due to occurred issue ["
                               << errno << "/" << strerror(errno)
                               << "]");
            BOOST_FAIL("fork() failed");
        } else if (child == 0) {
            //
            // Child process - producer
            exit(producer(q, Iterations, postedData[idx]));
        }

        resMap.emplace(child, ResultMap_t::mapped_type({0, 0}, idx));
        children.emplace(child);
        childrenRun.emplace(child);
    }

    //
    // Parent process - consumer
    BOOST_TEST_MESSAGE("Start consumer running");

    bool res = consumer(q, resMap, receivedCount, children);

    if (res == false) {
        return;
    }

    while (childrenRun.empty() == false) {
        int status = -1;
        pid_t child = -1;

        if ((child = waitpid(-1, &status, 0)) < 0) {
            BOOST_TEST_MESSAGE("ERROR: waitpid() has failed due to occurred issue ["
                               << errno << "/" << strerror(errno)
                               << "]");
            BOOST_FAIL("waitpid() failed");
        } else {
            childrenRun.erase(child);
        }
    }

    //
    // Validate results
    BOOST_CHECK_EQUAL(receivedCount, Iterations * ProducerNumber);

    for (const auto& rData: resMap) {
        BOOST_TEST_MESSAGE("Check posted data by ["
                           << rData.first << "/" << rData.second.second
                           << "] producer");

        const auto& pData = postedData[rData.second.second];

        BOOST_CHECK_EQUAL(rData.second.first.postedMsgNum_, Iterations);
        BOOST_CHECK_EQUAL(rData.second.first.postedMsgNum_, pData.postedMsgNum_);

        BOOST_TEST_MESSAGE("rData.postedDataHash_: ["
                           << std::hex << std::setw(16) << std::right << rData.second.first.postedDataHash_
                           << "]");
        BOOST_TEST_MESSAGE("pData.postedDataHash_: ["
                           << std::hex << std::setw(16) << std::right << pData.postedDataHash_
                           << "]");

        BOOST_CHECK_EQUAL(rData.second.first.postedDataHash_, pData.postedDataHash_);
    }
}

BOOST_AUTO_TEST_SUITE_END()
