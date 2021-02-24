// File		:Utils.h
// Author	:Victor Kovalevich
// Created	:Tue Nov  3 11:48:35 +03 2020
#pragma once
#include "Defender/Common/Types.h"
#include <boost/property_tree/ptree.hpp>
#include <boost/filesystem.hpp>
#include <type_traits>
#include <deque>
#include <set>
#include <functional>
#include <memory>
#include <atomic>
#include <cstdint>
#include <sys/syscall.h>

namespace Defender {
namespace Common {

//!
//! @ingroup common
//!
//! @brief Functor with no arguments, intended to be used with
//!        @ref WeakBinder
//!
using WeekBinderFunctor_t = std::function<void()>;

//!
//! @ingroup common
//!
//! @brief Boost specific handler with a single argument, intended to be used with
//!        @ref WeakBinder
//!
using WeekBinderFunctorUno_t = std::function<void(const boost::system::error_code)>;

//!
//! @ingroup common
//!
//! @brief Boost specific handler with a couple of arguments, intended to be used with
//!        @ref WeakBinder
//!
using WeekBinderFunctorBi_t = std::function<void(const boost::system::error_code, const std::size_t)>;

//!
//! @ingroup common
//!
//! @enum ExitCode
//!
//! @brief Status values to be returned to calling shell via `exit` / `exit_`
//!        function (an application is exiting)
//!
//! @var ExitCode::SUCCESS
//! Application completes running successfully
//!
//! @var ExitCode::DISPLAY_HELP
//! Application has displayed usage information and completes running
//! successfully
//!
//! @var ExitCode::DISPLAY_VERSION
//! Application has displayed version information and completes running
//! successfully
//!
//! @var ExitCode::ERROR_IN_COMMAND_LINE
//! Application has run into an issue parsing passed arguments
//!
//! @var ExitCode::NO_SUCCESS
//! Application has run into an issue and stops running abnormally
//!
enum ExitCode {
    SUCCESS = 0,
    DISPLAY_HELP = 1,
    DISPLAY_VERSION = 2,
    ERROR_IN_COMMAND_LINE = 3,
    NO_SUCCESS = 4
};

using ExitCode_t = enum ExitCode;

//!
//! @ingroup common
//!
//! @brief Week pointer based wrapper
//!
//! @details This template is intended to be used as a wrapper over an object
//!          encapsulated into a shared pointer but due to any reasons passed
//!          into a calling routine by using of its direct reference; it is
//!          expected such an object is derived from
//!          `std::enable_shared_from_this` or `boost::enable_shared_from_this`;
//!          given template make using of such kinds of objects safer and allows
//!          to avoid `heap-use-after-free` issues
//!
//! @tparam Class object type to be wrapped
//! @tparam Functor callable object type to be invoked via given wrapper, see
//!         * @ref WeekBinderFunctor_t
//!         * @ref WeekBinderFunctorUno_t
//!         * @ref WeekBinderFunctorBi_t
//!
template <class Class,
          class Functor>
class WeakBinder {
public:
    //!
    //! @brief Constructor
    //!
    //! @param[in] c object to be wrapped, expected it is derived from
    //!              * `std::enable_shared_from_this`
    //!              * `boost::enable_shared_from_this`
    //! @param[in] func functor inderect using `c` object and invoked via
    //!                 given  wrapper
    //!
    WeakBinder(Class& c,
               const Functor& func)
        : classPtr_(c.shared_from_this()),
          func_(func) {
    }

    //!
    //! @brief No parameter functor caller
    //!
    void operator()() {
        if (classPtr_.lock()) {
            func_();
        }
    }

    //!
    //! @brief One parameter functor caller
    //!
    //! @param[in] error boost ASIO error code
    //!
    void operator()(const boost::system::error_code error) {
        if (classPtr_.lock()) {
            func_(error);
        }
    }

    //!
    //! @brief Two parameters functor caller
    //!
    //! @param[in] error boost ASIO error code
    //! @param[in] size boost ASIO specific number of bytes processed
    //!
    void operator()(const boost::system::error_code error,
                    const std::size_t size) {
        if (classPtr_.lock()) {
            func_(error, size);
        }
    }

private:
    //!
    //! Weak pointer referring wrapped object
    //!
    std::weak_ptr<Class> classPtr_;

    //!
    //! Functor inderect using `classPtr_` and intended to be invoked via given
    //! wrapper
    //!
    Functor func_;
};

namespace Constants {
//!
//! @ingroup common
//!
//! @brief Begin of the Epoch constant (01.01.1970)
//!
extern const boost::posix_time::ptime Epoch;
}  // namespace Constants

//!
//! @ingroup common
//!
//! @brief Get network interface name by using of IP address bound to given
//!        device
//!
//! @param[in] bindAddress IP address
std::string
getIFaceFromIPAddress(const boost::asio::ip::address& bindAddress);

//!
//! @ingroup common
//!
//! @brief Get Ethernet/MAC address of given network device
//!
//! @param[in] iface network interface name
//! @param[out] address Ethernet/MAC address
//!
void getEthernetAddressFromIFace(const std::string& iface,
                                 Defender::Common::EthernetAddress_t& address);

//!
//! @ingroup common
//!
//! @brief Get Ethernet/MAC address of a network device associated with
//!        (bound to) passed IP address
//!
//! @param[in] bindAddress network interface IP address
//! @param[out] address Ethernet/MAC address
//!
void getEthernetAddressFromIPAddress(const boost::asio::ip::address& bindAddress,
                                     Defender::Common::EthernetAddress_t& address);

using IPAddressList_t = std::deque<boost::asio::ip::address>;

//!
//! @ingroup common
//!
//! @brief Get IP addresses associated with given network device
//!
//! @param[in] iface network device name
//! @param[out] ipAddrs resulting list of IP addresses
//!
void getIfaceIPAddress(const std::string& iface,
                       Defender::Common::IPAddressList_t& ipAddrs);

using tid_t = pid_t;

//!
//! @ingroup common
//!
//! @brief Get current thread ID (platform specific)
//!
inline tid_t getTid() {
#ifdef __APPLE__
    return syscall(SYS_thread_selfid);
#else
#if defined(__GLIBC__) && !defined(__UCLIBC__) && !defined(__MUSL__)
    //
    // NOTE: `gettid` routine appears in glibC 2.30
    //
#if __GLIBC_MINOR__ >= 30
    return gettid();
#else
    return syscall(SYS_gettid);
#endif  // __GLIBC_MINOR__ >= 30
#else
#error gettid() is not supported yet on given platform
#endif  // __GLIBC__ && !__UCLIBC__ && !__MUSL__
#endif  // __APPLE__
}
//!
//! @ingroup common
//!
//! @brief CPU affinity policy abstraction
//!
class IProcessCPUAffinityPolicyUnit {
public:
    //!
    //! @brief Apply implemented CPU affinity policy
    //!
    virtual void operator()() = 0;

    virtual ~IProcessCPUAffinityPolicyUnit() = default;
};

using IProcessCPUAffinityPolicyUnitSPtr_t = std::shared_ptr<IProcessCPUAffinityPolicyUnit>;

//!
//! @ingroup common
//!
//! @brief Supported CPU affiniy policies
//!
//! @var CPUAffinityPolicy::InheritParentProcessPolicy
//! Inherit parent process CPU affiniy policy
//!
//! @var CPUAffinityPolicy::AnyApartParentProcessPolicy
//! Use any CPU unit except one where parent process is running
//!
//! @var CPUAffinityPolicy::SetProcessCPUAffinityPolicy
//! Use specific CPU units
//!
enum class CPUAffinityPolicy {
    InheritParentProcessPolicy,
    AnyApartParentProcessPolicy,
    SetProcessCPUAffinityPolicy
};

using CPUSet_t = std::set<std::size_t>;

//!
//! @ingroup common
//!
//! @brief CPU Affinity Policy Unit abstract builder
//!
//! @param[in] policy CPU Affinity Policy Unit type
//! @param[in] cpus a list of CPU units used if `SetProcessCPUAffinityPolicy`
//!                 type is passed
//!
IProcessCPUAffinityPolicyUnitSPtr_t
getProcessCPUAffinityPolicyUnit(const CPUAffinityPolicy policy = CPUAffinityPolicy::InheritParentProcessPolicy,
                                const CPUSet_t& cpus = CPUSet_t());

//!
//! @ingroup common
//!
//! @brief A class supporting start/stop operations with manageable state
//!
class Stopable {
public:
    //!
    //! @brief Constructor
    //!
    Stopable();
    Stopable(const Stopable&) = delete;
    Stopable(Stopable&&) = delete;
    ~Stopable() = default;

    //!
    //! @brief Start an object running
    virtual void start();

    //!
    //! @brief Init stopping of an object running
    //!
    virtual void stop();

    //!
    //! @brief Complete stop operation
    //!
    virtual void stopCompleted();

    //!
    //! @brief Examine running state
    //!
    //! @return `true` if the object is in no `stopped` state
    //!
    virtual bool isRunning() const;

    //!
    //! @brief Examine stopped state
    //!
    //! @return `true` state if object is not running and stop process
    //!         has completed
    //!
    virtual bool isStopped() const;

private:
    //!
    //! Running/stopping state
    //!
    std::atomic<bool> stopped_;

    //!
    //! Stop completed state
    //!
    std::atomic<bool> stopCompleted_;
};

//!
//! @ingroup common
//!
//! @brief Do a double fork used by daemonize operation
//!
//! @param[in] doChDir boolean flag if resulting forked process changes its
//!                    working directory to "/"
//! @param[in] doCloseStdStreams boolean flag if resulting forked process closes
//!                              standard input and output streams
//!
//! @return PID (process ID) of resulting forked process (in parent process
//!         scope); 0 in spawned process scope; if an error occurs an exception
//!         is thrown
//!
pid_t doubleFork(const bool doChDir, const bool doCloseStdStreams);

//!
//! @ingroup common
//!
//! @brief A wrapper over a functor intended to be called at function return
//!        (exit out of a scope)
//!
//! @tparam Func functor type
//!
template <class Func = std::function<void()>> class CallAtReturn {
public:
    //!
    //! @brief Constructor (remember called functor)
    //!
    //! @param[in] func functor to be invoked
    //!
    CallAtReturn(const Func& func)
        : func_(func) {
    }

    //!
    //! @brief Destructor (invoke remembered functor)
    //!
    ~CallAtReturn() {
        if (func_) {
            func_();
        }
    }

private:
    //!
    //! Functor to be remembered/called
    //!
    Func func_;
};

}  // namespace Common
}  // namespace Defender
