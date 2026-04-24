// File		:Utils.cpp
// Author	:Victor Kovalevich
// Created	:Fri Nov  6 18:30:46 2020
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif  // !_GNU_SOURCE

#include "Defender/Common/ForkedLog.h"
#include "Defender/Common/Utils.h"
#include <thread>
#include <exception>
#include <format>
#include <sys/types.h>
#include <sys/socket.h>
#include <string.h>
#include <errno.h>
#include <sched.h>

#ifndef __linux__
#define cpu_set_t void
#endif  // __linux__

using namespace Defender;
using namespace Defender::Common;

namespace {
const int STDIN = 0;
const int STDOUT = 1;
const int STDERR = 2;

class InheritParentProcessCPUAffinityPolicyUnit: public IProcessCPUAffinityPolicyUnit {
public:
    virtual void operator()() override {
    }
};

using InheritParentProcessCPUAffinityPolicyUnitSPtr_t = std::shared_ptr<InheritParentProcessCPUAffinityPolicyUnit>;

class AnyApartParentProcessCPUAffinityPolicyUnit: public IProcessCPUAffinityPolicyUnit {
public:
    AnyApartParentProcessCPUAffinityPolicyUnit()
        : pCPUSet_(nullptr),
          pParentCPUSet_(nullptr),
          cpuNumber_(std::thread::hardware_concurrency()) {
#ifdef __linux__
        if ((pCPUSet_ = CPU_ALLOC(cpuNumber_)) == NULL ||
            (pParentCPUSet_ = CPU_ALLOC(cpuNumber_)) == NULL) {
            auto error = std::format("Unable to initialize CPU set unit due to occurred error [{}][{}]",
                                     errno,
                                     strerror(errno));
            // fprintf(stderr,
            //         "[ERROR][%s]: [%s]\n",
            //         __FUNCTION__,
            //         os.str().c_str());
            GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
        }

        const size_t size = CPU_ALLOC_SIZE(cpuNumber_);

        CPU_ZERO_S(size, pCPUSet_);
        CPU_ZERO_S(size, pParentCPUSet_);
        if (sched_getaffinity(getTid(),
                              size,
                              pParentCPUSet_)) {
            auto error = std::format("Unable to get CPU affinity of [{}] thread "
                                     "of [{}] process to occurred error [{}][{}]",
                                     getTid(),
                                     getpid(),
                                     errno,
                                     strerror(errno));
            // fprintf(stderr,
            //         "[ERROR][%s]: [%s]\n",
            //         __FUNCTION__,
            //         os.str().c_str());
            GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
        }

        // fprintf(stderr,
        //         "[INFO][%s]: inherited CPU affinity of [%d] parent process: [%#lx]\n",
        //         __FUNCTION__,
        //         getppid(),
        //         *((uint64_t*)pParentCPUSet_));

        bool bSet = false;

        for (size_t id = 0; id < cpuNumber_; id++) {
            if (!CPU_ISSET_S(id, size, pParentCPUSet_)) {
                CPU_SET_S(id, size, pCPUSet_);
                bSet = true;
            }
        }

        if (!bSet) {
            memcpy(pCPUSet_, pParentCPUSet_, size);
        }

        // fprintf(stderr,
        //         "[INFO][%s]: child process/thread CPU affinity: [%#lx]\n",
        //         __FUNCTION__,
        //         *((uint64_t*)pCPUSet_));
#else
        GL_FORKED_LOG_THROW(std::runtime_error("Not supported yet on given platform"));
#endif  //  __linux__
    }

    virtual ~AnyApartParentProcessCPUAffinityPolicyUnit() {
#ifdef __linux__
        if (pCPUSet_) {
            CPU_FREE(pCPUSet_);
        }

        if (pParentCPUSet_) {
            CPU_FREE(pParentCPUSet_);
        }
#endif  //  __linux__
    }

    virtual void operator()() override {
#ifdef __linux__
        if (pCPUSet_) {
            if (sched_setaffinity(getTid(), CPU_ALLOC_SIZE(cpuNumber_), pCPUSet_)) {
                auto error = std::format("Unable to change CPU affinity of [{}] thread "
                                         "of [{}] process ({}, {}, {:p}) due to occurred "
                                         "error [{}][{}]",
                                         getTid(),
                                         getpid(),
                                         getTid(),
                                         CPU_ALLOC_SIZE(cpuNumber_),
                                         reinterpret_cast<void*>(pCPUSet_),
                                         errno,
                                         strerror(errno));
                // fprintf(stderr,
                //         "[ERROR][%s]: [%s]\n",
                //         __FUNCTION__,
                //         os.str().c_str());
                GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
            }
        }
#else
        GL_FORKED_LOG_THROW(std::runtime_error("Not supported yet on given platform"));
#endif  //  __linux__
    }

private:
    cpu_set_t* pCPUSet_;
    cpu_set_t* pParentCPUSet_;
    size_t cpuNumber_;
};

using AnyApartParentProcessCPUAffinityPolicyUnitSPtr_t = std::shared_ptr<AnyApartParentProcessCPUAffinityPolicyUnit>;

class SetProcessCPUAffinityPolicyUnit: public IProcessCPUAffinityPolicyUnit {
public:
    SetProcessCPUAffinityPolicyUnit(const CPUSet_t& cpus)
        : pCPUSet_(nullptr),
          cpuNumber_(std::thread::hardware_concurrency()) {
#ifdef __linux__
        if ((pCPUSet_ = CPU_ALLOC(cpuNumber_)) == NULL) {
            auto error = std::format("Unable to initialize CPU set unit due to occurred error [{}][{}]",
                                     errno,
                                     strerror(errno));
            GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
        }
        const size_t size = CPU_ALLOC_SIZE(cpuNumber_);
        CPU_ZERO_S(size, pCPUSet_);
        for (const CPUSet_t::value_type& cpuId: cpus) {
            CPU_SET_S(cpuId, size, pCPUSet_);
        }
        // fprintf(stderr,
        //         "[INFO][%s]: child thread CPU affinity: [%#lx]\n",
        //         __FUNCTION__,
        //         *((uint64_t*)pCPUSet_));
#else
        GL_FORKED_LOG_THROW(std::runtime_error("Not supported yet on given platform"));
#endif  //  __linux__
    }

    virtual ~SetProcessCPUAffinityPolicyUnit() {
#ifdef __linux__
        if (pCPUSet_) {
            CPU_FREE(pCPUSet_);
        }
#endif  //  __linux__
    }

    virtual void operator()() override {
#ifdef __linux__
        if (pCPUSet_) {
            if (sched_setaffinity(getTid(), CPU_ALLOC_SIZE(cpuNumber_), pCPUSet_)) {
                auto error = std::format("Unable to set up CPU affinity of [{}] thread "
                                         "of [{}] process to occurred error [{}][{}]",
                                         getTid(),
                                         getpid(),
                                         errno,
                                         strerror(errno));
                // fprintf(stderr,
                //         "[ERROR][%s]: [%s]\n",
                //         __FUNCTION__,
                //         os.str().c_str());
                GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
            }
        }
#else
        GL_FORKED_LOG_THROW(std::runtime_error("Not supported yet on given platform"));
#endif  //  __linux__
    }

private:
    cpu_set_t* pCPUSet_;
    size_t cpuNumber_;
};

using SetProcessCPUAffinityPolicyUnitSPtr_t = std::shared_ptr<SetProcessCPUAffinityPolicyUnit>;

}  // namespace

namespace Defender {
namespace Common {

const char* toString(const Protocol_t protocol) {
#ifdef PROTOCOL_DEFS
#ifdef PROTOCOL_DEF
#undef PROTOCOL_DEF
#define PROTOCOL_DEF(p, s)           \
    if (protocol == Protocol_t::p) { \
        return s;                    \
    }
    PROTOCOL_DEFS;
#endif  // PROTOCOL_DEF
#endif  // PROTOCOL_DEFS
    return "";
}

IProcessCPUAffinityPolicyUnitSPtr_t getProcessCPUAffinityPolicyUnit(const CPUAffinityPolicy policy,
                                                                    const CPUSet_t& cpus /*= CPUSet_t()*/) {
    switch (policy) {
        case CPUAffinityPolicy::InheritParentProcessPolicy:
            return std::make_shared<InheritParentProcessCPUAffinityPolicyUnitSPtr_t::element_type>();

        case CPUAffinityPolicy::AnyApartParentProcessPolicy:
            return std::make_shared<AnyApartParentProcessCPUAffinityPolicyUnitSPtr_t::element_type>();

        case CPUAffinityPolicy::SetProcessCPUAffinityPolicy:
            if (!cpus.empty()) {
                return std::make_shared<SetProcessCPUAffinityPolicyUnitSPtr_t::element_type>(cpus);
            }
    }

    return std::make_shared<InheritParentProcessCPUAffinityPolicyUnitSPtr_t::element_type>();
}

Stopable::Stopable()
    : stopped_(true),
      stopCompleted_(false) {
}

void Stopable::start() {
    stopped_.store(false, std::memory_order_release);
    stopCompleted_.store(false, std::memory_order_release);
}

void Stopable::stop() {
    stopped_.store(true, std::memory_order_release);
    stopCompleted_.store(false, std::memory_order_release);
}

void Stopable::stopCompleted() {
    stopCompleted_.store(true, std::memory_order_release);
}

bool Stopable::isRunning() const {
    return !stopped_.load(std::memory_order_consume);
}

bool Stopable::isStopped() const {
    return stopCompleted_.load(std::memory_order_consume);
}

pid_t doubleFork(const bool doChDir, const bool doCloseStdStreams) {
    //
    // First fork
    pid_t pid = -1;
    int sv[2] = {-1, -1};

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) < 0) {
        auto error = std::format("Unable to create a socket pair due to occurred issue [{}][{}]",
                                 errno,
                                 strerror(errno));
        GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
    }

    if ((pid = fork()) < 0) {
        auto error = std::format("Unable to fork new process (fist fork) due to occurred issue [{}][{}]",
                                 errno,
                                 strerror(errno));
        GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
    }

    if (pid > 0) {
        pid_t resPID = -1;
        ssize_t restSize = sizeof(resPID);
        int status = 0;

        std::int8_t* p = reinterpret_cast<std::int8_t*>(&resPID);

        while (restSize) {
            ssize_t res = read(sv[0], p, restSize);

            if (res < 0) {
                auto error = std::format("Unable to get the second spawned process PID due to occurred issue [{}][{}]",
                                         errno,
                                         strerror(errno));
                GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
            }

            restSize -= res;
            p += res;
        }

        waitpid(pid, &status, 0);
        close(sv[0]);

        return resPID;
    }

    //
    // Child process #1
    // fprintf(stderr,
    //         "%s[%d]: fork#1 child process\n",
    //         __PRETTY_FUNCTION__,
    //         getpid());

    //
    // The child process becomes session leader
    if (setsid() < 0) {
        fprintf(stderr,
                "%s[%d]: setsid(): [%s]\n",
                __FUNCTION__,
                getpid(),
                strerror(errno));
        exit(NO_SUCCESS);
    }

    //
    // Catch, ignore and handle signals
    signal(SIGCHLD, SIG_IGN);
    signal(SIGHUP, SIG_IGN);

    //
    // Second fork
    if ((pid = fork()) < 0) {
        //
        // An error occurred
        fprintf(stderr,
                "%s[%d]: fork(): [%s]\n",
                __FUNCTION__,
                getpid(),
                strerror(errno));
        exit(NO_SUCCESS);
    }

    //
    // Let the parent terminate
    if (pid > 0) {
        std::int8_t* p = reinterpret_cast<std::int8_t*>(&pid);
        ssize_t restSize = sizeof(pid);

        while (restSize) {
            ssize_t res = write(sv[1], p, restSize);

            if (res < 0) {
                close(sv[1]);
                exit(NO_SUCCESS);
            }

            restSize -= res;
            p += res;
        }

        close(sv[1]);

        exit(SUCCESS);
    }

    //
    // Child process #2
    // fprintf(stderr,
    //         "%s[%d]: fork#2 child process\n",
    //         __FUNCTION__,
    //         getpid());

    //
    // Set new file permissions
    umask(0);

    //
    // Change the working directory to the root directory
    if (doChDir) {
        chdir("/");
    }

    //
    // Close open standard streams
    if (doCloseStdStreams) {
        for (int fd: {STDIN, STDOUT, STDERR}) {
            close(fd);
        }
    }

    return 0;
}

}  // namespace Common
}  // namespace Defender

#undef _GNU_SOURCE
