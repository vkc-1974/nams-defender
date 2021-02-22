// File		:IForkedLoggerWrapper.h
// Author	:Victor Kovalevich
// Created	:Tue Nov  3 11:31:26 +03 2020
#pragma once

namespace Defender {
namespace Common {

//!
//! @ingroup forked_logger
//!
//! @brief Abstract wrapper (facade) to provide unified access to different
//!        Forked Logger specialisations
//!
class IForkedLoggerWrapper {
public:
    virtual ~IForkedLoggerWrapper() = default;

    //!
    //! @brief Check if publishing of EMERG messages is allowed
    //!
    //! @return `true` if EMERG messages are allowed,
    //!         `false` if EMERG messages are disabled
    //!
    virtual bool isEmergEnabled() const = 0;

    //!
    //! @brief Check if publishing of FATAL messages is allowed
    //!
    //! @return `true` if FATAL messages are allowed,
    //!         `false` if FATAL messages are disabled
    //!
    virtual bool isFatalEnabled() const = 0;

    //!
    //! @brief Check if ALERT publishing of  messages is allowed
    //!
    //! @return `true` if ALERT messages are allowed,
    //!         `false` if ALERT messages are disabled
    //!
    virtual bool isAlertEnabled() const = 0;

    //!
    //! @brief Check if publishing of CRIT messages is allowed
    //!
    //! @return `true` if CRIT messages are allowed,
    //!         `false` if CRIT messages are disabled
    //!
    virtual bool isCritEnabled() const = 0;

    //!
    //! @brief Check if publishing of ERROR messages is allowed
    //!
    //! @return `true` if ERROR messages are allowed,
    //!         `false` if ERROR messages are disabled
    //!
    virtual bool isErrorEnabled() const = 0;

    //!
    //! @brief Check if PROD mode is activated
    //!
    //! @return `true` if PROD mode is activated,
    //!         `false` if PROD mode is disabled
    //!
    virtual bool isProdMode() const = 0;

    //!
    //! @brief Check if publishing of WARN messages is allowed
    //!
    //! @return `true` if WARN messages are allowed,
    //!         `false` if WARN messages are disabled
    //!
    virtual bool isWarnEnabled() const = 0;

    //!
    //! @brief Check if publishing of NOTICE messages is allowed
    //!
    //! @return `true` if NOTICE messages are allowed,
    //!         `false` if NOTICE messages are disabled
    //!
    virtual bool isNoticeEnabled() const = 0;

    //!
    //! @brief Check if publishing of INFO messages is allowed
    //!
    //! @return `true` if INFO messages are allowed,
    //!         `false` if INFO messages are disabled
    //!
    virtual bool isInfoEnabled() const = 0;

    //!
    //! @brief Check if publishing of DEBUG messages is allowed
    //!
    //! @return `true` if DEBUG messages are allowed,
    //!         `false` if DEBUG messages are disabled
    //!
    virtual bool isDebugEnabled() const = 0;

    //!
    //! @brief Increase Log Priority level (increase log detail level)
    //!
    virtual void increaseLogPriorityLevel() = 0;

    //!
    //! @brief Decrease Log Priority level (decrease log detail level)
    //!
    virtual void decreaseLogPriorityLevel() = 0;

    //!
    //! @brief Activate PROD mode
    //!
    virtual void turnLogFacilitiesIntoProdMode() = 0;

    //!
    //! @brief Activate INFO mode
    //!
    virtual void turnLogFacilitiesIntoInfoMode() = 0;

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
    virtual void keepFlushProcessRunning(const bool flag = true) = 0;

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
    virtual void resetMessageProducer(const bool flag = true) = 0;

    //!
    //! @brief Publish EMERG diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void emerg(const char *format, ...) __attribute__((format(printf, 2, 3))) = 0;

    //!
    //! @brief Publish FATAL diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void fatal(const char *format, ...) __attribute__((format(printf, 2, 3))) = 0;

    //!
    //! @brief Publish ALERT diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void alert(const char *format, ...) __attribute__((format(printf, 2, 3))) = 0;

    //!
    //! @brief Publish CRIT diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void crit(const char *format, ...) __attribute__((format(printf, 2, 3))) = 0;

    //!
    //! @brief Publish ERROR diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void error(const char *format, ...) __attribute__((format(printf, 2, 3))) = 0;

    //!
    //! @brief Publish WARN diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void warn(const char *format, ...) __attribute__((format(printf, 2, 3))) = 0;

    //!
    //! @brief Publish NOTICE diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void notice(const char *format, ...) __attribute__((format(printf, 2, 3))) = 0;

    //!
    //! @brief Publish INFO diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void info(const char *format, ...) __attribute__((format(printf, 2, 3))) = 0;

    //!
    //! @brief Publish DEBUG diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void debug(const char *format, ...) __attribute__((format(printf, 2, 3))) = 0;

    //!
    //! @brief Publish EMERG diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void emergt(const Defender::Common::tid_t tid, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish FATAL diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void fatalt(const Defender::Common::tid_t tid, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish ALERT diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void alertt(const Defender::Common::tid_t tid, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish CRIT diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void critt(const Defender::Common::tid_t tid, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish ERROR diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void errort(const Defender::Common::tid_t tid, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish WARN diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void warnt(const Defender::Common::tid_t tid, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish NOTICE diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void noticet(const Defender::Common::tid_t tid, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish INFO diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void infot(const Defender::Common::tid_t tid, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish DEBUG diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void debugt(const Defender::Common::tid_t tid, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish EMERG diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void emerg(const int signal, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish FATAL diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void fatal(const int signal, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish ALERT diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void alert(const int signal, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish CRIT diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void crit(const int signal, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish ERROR diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void error(const int signal, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish WARN diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void warn(const int signal, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish NOTICE diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void notice(const int signal, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish INFO diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void info(const int signal, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish DEBUG diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void debug(const int signal, const char *format, ...) __attribute__((format(printf, 3, 4))) = 0;

    //!
    //! @brief Publish EMERG diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void emergt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) __attribute__((format(printf, 4, 5))) = 0;

    //!
    //! @brief Publish FATAL diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void fatalt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) __attribute__((format(printf, 4, 5))) = 0;

    //!
    //! @brief Publish ALERT diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void alertt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) __attribute__((format(printf, 4, 5))) = 0;

    //!
    //! @brief Publish CRIT diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void critt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) __attribute__((format(printf, 4, 5))) = 0;

    //!
    //! @brief Publish ERROR diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void errort(const Defender::Common::tid_t tid, const int signal, const char *format, ...) __attribute__((format(printf, 4, 5))) = 0;

    //!
    //! @brief Publish WARN diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void warnt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) __attribute__((format(printf, 4, 5))) = 0;

    //!
    //! @brief Publish NOTICE diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void noticet(const Defender::Common::tid_t tid, const int signal, const char *format, ...) __attribute__((format(printf, 4, 5))) = 0;

    //!
    //! @brief Publish INFO diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void infot(const Defender::Common::tid_t tid, const int signal, const char *format, ...) __attribute__((format(printf, 4, 5))) = 0;

    //!
    //! @brief Publish DEBUG diagnostic message in a signal handler
    //!
    //! @param[in] tid thread ID
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void debugt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) __attribute__((format(printf, 4, 5))) = 0;
};

using IForkedLoggerWrapperSPtr_t = std::shared_ptr<IForkedLoggerWrapper>;

//!
//! @ingroup forked_logger
//!
//! @brief Global application wide manager (singleton) providing access
//!               to Forked Logger instance
//!
class GlobalForkedLoggerManager {
public:
    using IForkedLoggerWrapper_t = IForkedLoggerWrapperSPtr_t::element_type;

    //!
    //! @brief Constructor
    //!
    GlobalForkedLoggerManager()
        : zeroLogger_(std::make_shared<typename ZeroLoggerSPtr_t::element_type>()),
          logger_(zeroLogger_) {
    }

    //!
    //! @brief Set up Forked Logger facade instance
    //!
    //! @param logger Forked Logger facade instance
    //!
    static void set(const IForkedLoggerWrapperSPtr_t &logger) {
        if (logger) {
            Manager.logger_ = logger;
        }
    }

    //!
    //! @brief Reset operation, logger facade is set to Zero Logger
    //!
    static void reset() {
        Manager.logger_ = Manager.zeroLogger_;
    }

    //!
    //! @brief Get access to encapsulated Forked Logger facade instance
    //!
    //! @return Forked Logger facade instance encapsulated
    //!
    static IForkedLoggerWrapper_t &get() {
        assert(Manager.logger_);
        return *(Manager.logger_.get());
    }

private:
    //!
    //! @brief Zero Logger implementation
    //!
    class ZeroLogger: public IForkedLoggerWrapper_t {
    public:
        virtual bool isEmergEnabled() const override {
            return false;
        }

        virtual bool isFatalEnabled() const override {
            return false;
        }

        virtual bool isAlertEnabled() const override {
            return false;
        }

        virtual bool isCritEnabled() const override {
            return false;
        }

        virtual bool isErrorEnabled() const override {
            return false;
        }

        virtual bool isProdMode() const override {
            return false;
        }

        virtual bool isWarnEnabled() const override {
            return false;
        }

        virtual bool isNoticeEnabled() const override {
            return false;
        }

        virtual bool isInfoEnabled() const override {
            return false;
        }

        virtual bool isDebugEnabled() const override {
            return false;
        }

        virtual void increaseLogPriorityLevel() override {
        }

        virtual void decreaseLogPriorityLevel() override {
        }

        virtual void turnLogFacilitiesIntoProdMode() override {
        }

        virtual void turnLogFacilitiesIntoInfoMode() override {
        }

        virtual void keepFlushProcessRunning(const bool flag = true) override {
        }

        virtual void resetMessageProducer(const bool flag = true) override {
        }

        virtual void emerg(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        }

        virtual void fatal(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        }

        virtual void alert(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        }

        virtual void crit(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        }

        virtual void error(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        }

        virtual void warn(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        }

        virtual void notice(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        }

        virtual void info(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        }

        virtual void debug(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        }

        virtual void emergt(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void fatalt(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void alertt(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void critt(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void errort(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void warnt(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void noticet(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void infot(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void debugt(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void emerg(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void fatal(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void alert(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void crit(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void error(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void warn(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void notice(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void info(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void debug(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        }

        virtual void emergt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        }

        virtual void fatalt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        }

        virtual void alertt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        }

        virtual void critt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        }

        virtual void errort(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        }

        virtual void warnt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        }

        virtual void noticet(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        }

        virtual void infot(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        }

        virtual void debugt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        }
    };

    using ZeroLoggerSPtr_t = std::shared_ptr<ZeroLogger>;

    //!
    //! Global application wide Forked Logger Manager instabce (singleton)
    //!
    static GlobalForkedLoggerManager Manager;

    //!
    //! Zero Logger
    //!
    ZeroLoggerSPtr_t zeroLogger_;

    //!
    //! Custom managable logger instance
    //!
    IForkedLoggerWrapperSPtr_t logger_;
};

}  // namespace Common
}  // namespace Defender
