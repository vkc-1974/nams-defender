// File		:ForkedLoggerWrapper.h
// Author	:Victor Kovalevich
// Created	:Tue Nov  3 11:29:28 +03 2020
#pragma once
#include "Defender/Common/IForkedLoggerWrapper.h"
#include <stdarg.h>

namespace Defender {
namespace Common {
//!
//! @ingroup forked_logger
//!
//! @brief Wrapper (facade) to provide unified access to different Forked Logger
//!        specialisations
//!
//! @tparam Logger Forked Logger specialization type
//!
template <class Logger> class ForkedLoggerWrapper: public Defender::Common::IForkedLoggerWrapper {
public:
    using Logger_t = Logger;
    using LoggerSPtr_t = std::shared_ptr<Logger_t>;
    using IForkedLoggerWrapper_t = Defender::Common::IForkedLoggerWrapper;

    //!
    //! @brief Constructor
    //!
    //! @param[in] logger logger specialization
    //!
    inline ForkedLoggerWrapper(const LoggerSPtr_t logger)
        : logger_(logger) {
    }

    virtual ~ForkedLoggerWrapper() = default;

    //!
    //! @brief Check if publishing of EMERG messages is allowed
    //!
    //! @return `true` if EMERG messages are allowed,
    //!         `false` if EMERG messages are disabled
    //!
    virtual bool isEmergEnabled() const override {
        return logger_->isEmergEnabled();
    }

    //!
    //! @brief Check if publishing of FATAL messages is allowed
    //!
    //! @return `true` if FATAL messages are allowed,
    //!         `false` if FATAL messages are disabled
    //!
    virtual bool isFatalEnabled() const override {
        return logger_->isFatalEnabled();
    }

    //!
    //! @brief Check if ALERT publishing of  messages is allowed
    //!
    //! @return `true` if ALERT messages are allowed,
    //!         `false` if ALERT messages are disabled
    //!
    virtual bool isAlertEnabled() const override {
        return logger_->isAlertEnabled();
    }

    //!
    //! @brief Check if publishing of CRIT messages is allowed
    //!
    //! @return `true` if CRIT messages are allowed,
    //!         `false` if CRIT messages are disabled
    //!
    virtual bool isCritEnabled() const override {
        return logger_->isCritEnabled();
    }

    //!
    //! @brief Check if publishing of ERROR messages is allowed
    //!
    //! @return `true` if ERROR messages are allowed,
    //!         `false` if ERROR messages are disabled
    //!
    virtual bool isErrorEnabled() const override {
        return logger_->isErrorEnabled();
    }

    //!
    //! @brief Check if PROD mode is activated
    //!
    //! @return `true` if PROD mode is activated,
    //!         `false` if PROD mode is disabled
    //!
    virtual bool isProdMode() const override {
        return logger_->isProdMode();
    }

    //!
    //! @brief Check if publishing of WARN messages is allowed
    //!
    //! @return `true` if WARN messages are allowed,
    //!         `false` if WARN messages are disabled
    //!
    virtual bool isWarnEnabled() const override {
        return logger_->isWarnEnabled();
    }

    //!
    //! @brief Check if publishing of NOTICE messages is allowed
    //!
    //! @return `true` if NOTICE messages are allowed,
    //!         `false` if NOTICE messages are disabled
    //!
    virtual bool isNoticeEnabled() const override {
        return logger_->isNoticeEnabled();
    }

    //!
    //! @brief Check if publishing of INFO messages is allowed
    //!
    //! @return `true` if INFO messages are allowed,
    //!         `false` if INFO messages are disabled
    //!
    virtual bool isInfoEnabled() const override {
        return logger_->isInfoEnabled();
    }

    //!
    //! @brief Check if publishing of DEBUG messages is allowed
    //!
    //! @return `true` if DEBUG messages are allowed,
    //!         `false` if DEBUG messages are disabled
    //!
    virtual bool isDebugEnabled() const override {
        return logger_->isDebugEnabled();
    }

    //!
    //! @brief Increase Log Priority level (increase log detail level)
    //!
    virtual void increaseLogPriorityLevel() override {
        logger_->increaseLogPriorityLevel();
    }

    //!
    //! @brief Decrease Log Priority level (decrease log detail level)
    //!
    virtual void decreaseLogPriorityLevel() override {
        logger_->decreaseLogPriorityLevel();
    }

    //!
    //! @brief Activate PROD mode
    //!
    virtual void turnLogFacilitiesIntoProdMode() override {
        logger_->turnLogFacilitiesIntoProdMode();
    }

    //!
    //! @brief Activate INFO mode
    //!
    virtual void turnLogFacilitiesIntoInfoMode() override {
        logger_->turnLogFacilitiesIntoInfoMode();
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
    virtual void keepFlushProcessRunning(const bool flag = true) override {
        logger_->keepFlushProcessRunning(flag);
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
    virtual void resetMessageProducer(const bool flag = true) override {
        logger_->resetMessageProducer(flag);
    }

    //!
    //! @brief Publish EMERG diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void emerg(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logger_->logva(LogPriority::Emerg, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish FATAL diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void fatal(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logger_->logva(LogPriority::Fatal, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ALERT diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void alert(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logger_->logva(LogPriority::Alert, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish CRIT diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void crit(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logger_->logva(LogPriority::Crit, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ERROR diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void error(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logger_->logva(LogPriority::Error, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish WARN diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void warn(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logger_->logva(LogPriority::Warn, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish NOTICE diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void notice(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logger_->logva(LogPriority::Notice, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish INFO diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void info(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logger_->logva(LogPriority::Info, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish DEBUG diagnostic message
    //!
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void debug(const char *format, ...) override __attribute__((format(printf, 2, 3))) {
        va_list args;
        va_start(args, format);
        logger_->logva(LogPriority::Debug, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish EMERG diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void emergt(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, LogPriority::Emerg, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish FATAL diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void fatalt(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, LogPriority::Fatal, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ALERT diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void alertt(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, LogPriority::Alert, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish CRIT diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void critt(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, LogPriority::Crit, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ERROR diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void errort(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, LogPriority::Error, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish WARN diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void warnt(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, LogPriority::Warn, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish NOTICE diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void noticet(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, LogPriority::Notice, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish INFO diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void infot(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, LogPriority::Info, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish DEBUG diagnostic message
    //!
    //! @param[in] tid thread ID
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void debugt(const Defender::Common::tid_t tid, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, LogPriority::Debug, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish EMERG diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void emerg(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logva(signal, LogPriority::Emerg, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish FATAL diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void fatal(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logva(signal, LogPriority::Fatal, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ALERT diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void alert(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logva(signal, LogPriority::Alert, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish CRIT diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void crit(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logva(signal, LogPriority::Crit, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish ERROR diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void error(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logva(signal, LogPriority::Error, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish WARN diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void warn(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logva(signal, LogPriority::Warn, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish NOTICE diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void notice(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logva(signal, LogPriority::Notice, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish INFO diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void info(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logva(signal, LogPriority::Info, format, args);
        va_end(args);
    }

    //!
    //! @brief Publish DEBUG diagnostic message in a signal handler
    //!
    //! @param[in] signal delivered signal number
    //! @param[in] format message representation format
    //! @param[in] ... variable argument lists
    //!
    virtual void debug(const int signal, const char *format, ...) override __attribute__((format(printf, 3, 4))) {
        va_list args;
        va_start(args, format);
        logger_->logva(signal, LogPriority::Debug, format, args);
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
    virtual void emergt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, signal, LogPriority::Emerg, format, args);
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
    virtual void fatalt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, signal, LogPriority::Fatal, format, args);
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
    virtual void alertt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, signal, LogPriority::Alert, format, args);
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
    virtual void critt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, signal, LogPriority::Crit, format, args);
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
    virtual void errort(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, signal, LogPriority::Error, format, args);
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
    virtual void warnt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, signal, LogPriority::Warn, format, args);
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
    virtual void noticet(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, signal, LogPriority::Notice, format, args);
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
    virtual void infot(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, signal, LogPriority::Info, format, args);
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
    virtual void debugt(const Defender::Common::tid_t tid, const int signal, const char *format, ...) override __attribute__((format(printf, 4, 5))) {
        va_list args;
        va_start(args, format);
        logger_->logvat(tid, signal, LogPriority::Debug, format, args);
        va_end(args);
    }

private:
    //!
    //! Logger specialization
    //!
    LoggerSPtr_t logger_;
};

template <class Logger> using ForkedLoggerWrapperSPtr = std::shared_ptr<ForkedLoggerWrapper<Logger>>;

//!
//! @brief Create a Forked Logger Wrapper (facade) instance
//!
//! @tparam Logger Forked Logger specialization instance
//! @param[in] logger pointer to a Forked Logger specialization instance
//!
//! @return Logger Forked Logger specialization instance
//!
template <class Logger> Defender::Common::IForkedLoggerWrapperSPtr_t
createForkedLoggerWrapper(const std::shared_ptr<Logger> &logger) {
    return std::make_shared<typename Defender::Common::ForkedLoggerWrapperSPtr<Logger>::element_type>(logger);
}

}  // namespace Common
}  // namespace Defender

#undef FORKED_LOG_THROW
#undef FORKED_LOG_RETHROW
#undef FORKED_START_DAEMONIZE_PARENT
#undef FORKED_COMPLETE_DAEMONIZE_PARENT
#undef FORKED_COMPLETE_DAEMONIZE_CHILD
#undef FORKED_BECOME_MESSAGE_PRODUCER_PARENT
#undef FORKED_BECOME_MESSAGE_PRODUCER_CHILD
#undef FORKED_LOG_EMERG
#undef FORKED_LOG_FATAL
#undef FORKED_LOG_ALERT
#undef FORKED_LOG_CRIT
#undef FORKED_LOG_ERROR
#undef FORKED_LOG_WARN
#undef FORKED_LOG_NOTICE
#undef FORKED_LOG_INFO
#undef FORKED_LOG_DEBUG
#undef FORKED_LOG_EMERGT
#undef FORKED_LOG_FATALT
#undef FORKED_LOG_ALERTT
#undef FORKED_LOG_CRITT
#undef FORKED_LOG_ERRORT
#undef FORKED_LOG_WARNT
#undef FORKED_LOG_NOTICET
#undef FORKED_LOG_INFOT
#undef FORKED_LOG_DEBUGT
#undef S_FORKED_LOG_EMERG
#undef S_FORKED_LOG_FATAL
#undef S_FORKED_LOG_ALERT
#undef S_FORKED_LOG_CRIT
#undef S_FORKED_LOG_ERROR
#undef S_FORKED_LOG_WARN
#undef S_FORKED_LOG_NOTICE
#undef S_FORKED_LOG_INFO
#undef S_FORKED_LOG_DEBUG
#undef S_FORKED_LOG_EMERGT
#undef S_FORKED_LOG_FATALT
#undef S_FORKED_LOG_ALERTT
#undef S_FORKED_LOG_CRITT
#undef S_FORKED_LOG_ERRORT
#undef S_FORKED_LOG_WARNT
#undef S_FORKED_LOG_NOTICET
#undef S_FORKED_LOG_INFOT
#undef S_FORKED_LOG_DEBUGT
#undef GL_FORKED_LOG_THROW
#undef GL_FORKED_LOG_RETHROW
#undef GL_FORKED_START_DAEMONIZE_PARENT
#undef GL_FORKED_COMPLETE_DAEMONIZE_PARENT
#undef GL_FORKED_COMPLETE_DAEMONIZE_CHILD
#undef GL_FORKED_BECOME_MESSAGE_PRODUCER_PARENT
#undef GL_FORKED_BECOME_MESSAGE_PRODUCER_CHILD
#undef GL_FORKED_LOG_EMERG
#undef GL_FORKED_LOG_FATAL
#undef GL_FORKED_LOG_ALERT
#undef GL_FORKED_LOG_CRIT
#undef GL_FORKED_LOG_ERROR
#undef GL_FORKED_LOG_WARN
#undef GL_FORKED_LOG_NOTICE
#undef GL_FORKED_LOG_INFO
#undef GL_FORKED_LOG_DEBUG
#undef GL_FORKED_LOG_EMERGT
#undef GL_FORKED_LOG_FATALT
#undef GL_FORKED_LOG_ALERTT
#undef GL_FORKED_LOG_CRITT
#undef GL_FORKED_LOG_ERRORT
#undef GL_FORKED_LOG_WARNT
#undef GL_FORKED_LOG_NOTICET
#undef GL_FORKED_LOG_INFOT
#undef GL_FORKED_LOG_DEBUGT
#undef GL_S_FORKED_LOG_EMERG
#undef GL_S_FORKED_LOG_FATAL
#undef GL_S_FORKED_LOG_ALERT
#undef GL_S_FORKED_LOG_CRIT
#undef GL_S_FORKED_LOG_ERROR
#undef GL_S_FORKED_LOG_WARN
#undef GL_S_FORKED_LOG_NOTICE
#undef GL_S_FORKED_LOG_INFO
#undef GL_S_FORKED_LOG_DEBUG
#undef GL_S_FORKED_LOG_EMERGT
#undef GL_S_FORKED_LOG_FATALT
#undef GL_S_FORKED_LOG_ALERTT
#undef GL_S_FORKED_LOG_CRITT
#undef GL_S_FORKED_LOG_ERRORT
#undef GL_S_FORKED_LOG_WARNT
#undef GL_S_FORKED_LOG_NOTICET
#undef GL_S_FORKED_LOG_INFOT
#undef GL_S_FORKED_LOG_DEBUGT

#ifdef FORKED_NO_LOG_DEBUG
#define SUPPRESS_EXTRA_DEBUG
#endif  // FORKED_NO_LOG_DEBUG

#define FORKED_START_DAEMONIZE_PARENT(logger, flag) \
    (logger).keepFlushProcessRunning((flag))

#define FORKED_COMPLETE_DAEMONIZE_PARENT(logger, flag) \
    (logger).keepFlushProcessRunning((flag))

#define FORKED_COMPLETE_DAEMONIZE_CHILD(logger, flag) \
    (logger).keepFlushProcessRunning((flag))

#define FORKED_BECOME_MESSAGE_PRODUCER_PARENT(logger, flag) \
    (logger).resetMessageProducer((flag))

#define FORKED_BECOME_MESSAGE_PRODUCER_CHILD(logger, flag) \
    (logger).resetMessageProducer((flag))

#define FORKED_LOG_EMERG(logger, format, ...)  \
    if ((logger).isEmergEnabled()) {           \
        (logger).emerg((format), __VA_ARGS__); \
    }

#define FORKED_LOG_FATAL(logger, format, ...)  \
    if ((logger).isFatalEnabled()) {           \
        (logger).fatal((format), __VA_ARGS__); \
    }

#define FORKED_LOG_ALERT(logger, format, ...)  \
    if ((logger).isAlertEnabled()) {           \
        (logger).alert((format), __VA_ARGS__); \
    }

#define FORKED_LOG_CRIT(logger, format, ...)  \
    if ((logger).isCritEnabled()) {           \
        (logger).crit((format), __VA_ARGS__); \
    }

#define FORKED_LOG_ERROR(logger, format, ...)  \
    if ((logger).isErrorEnabled()) {           \
        (logger).error((format), __VA_ARGS__); \
    }

#define FORKED_LOG_WARN(logger, format, ...)  \
    if ((logger).isWarnEnabled()) {           \
        (logger).warn((format), __VA_ARGS__); \
    }

#define FORKED_LOG_NOTICE(logger, format, ...)  \
    if ((logger).isNoticeEnabled()) {           \
        (logger).notice((format), __VA_ARGS__); \
    }

#define FORKED_LOG_INFO(logger, format, ...)  \
    if ((logger).isInfoEnabled()) {           \
        (logger).info((format), __VA_ARGS__); \
    }

#define FORKED_LOG_EMERGT(logger, tid, format, ...)    \
    if ((logger).isEmergEnabled()) {                   \
        (logger).emergt((tid), (format), __VA_ARGS__); \
    }

#define FORKED_LOG_FATALT(logger, tid, format, ...)    \
    if ((logger).isFatalEnabled()) {                   \
        (logger).fatalt((tid), (format), __VA_ARGS__); \
    }

#define FORKED_LOG_ALERTT(logger, tid, format, ...)    \
    if ((logger).isAlertEnabled()) {                   \
        (logger).alertt((tid), (format), __VA_ARGS__); \
    }

#define FORKED_LOG_CRITT(logger, tid, format, ...)    \
    if ((logger).isCritEnabled()) {                   \
        (logger).critt((tid), (format), __VA_ARGS__); \
    }

#define FORKED_LOG_ERRORT(logger, tid, format, ...)    \
    if ((logger).isErrorEnabled()) {                   \
        (logger).errort((tid), (format), __VA_ARGS__); \
    }

#define FORKED_LOG_WARNT(logger, tid, format, ...)    \
    if ((logger).isWarnEnabled()) {                   \
        (logger).warnt((tid), (format), __VA_ARGS__); \
    }

#define FORKED_LOG_NOTICET(logger, tid, format, ...)    \
    if ((logger).isNoticeEnabled()) {                   \
        (logger).noticet((tid), (format), __VA_ARGS__); \
    }

#define FORKED_LOG_INFOT(logger, tid, format, ...)    \
    if ((logger).isInfoEnabled()) {                   \
        (logger).infot((tid), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_EMERG(logger, signal, format, ...)  \
    if ((logger).isEmergEnabled()) {                     \
        (logger).emerg((signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_FATAL(logger, signal, format, ...)  \
    if ((logger).isFatalEnabled()) {                     \
        (logger).fatal((signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_ALERT(logger, signal, format, ...)  \
    if ((logger).isAlertEnabled()) {                     \
        (logger).alert((signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_CRIT(logger, signal, format, ...)  \
    if ((logger).isCritEnabled()) {                     \
        (logger).crit((signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_ERROR(logger, signal, format, ...)  \
    if ((logger).isErrorEnabled()) {                     \
        (logger).error((signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_WARN(logger, signal, format, ...)  \
    if ((logger).isWarnEnabled()) {                     \
        (logger).warn((signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_NOTICE(logger, signal, format, ...)  \
    if ((logger).isNoticeEnabled()) {                     \
        (logger).notice((signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_INFO(logger, signal, format, ...)  \
    if ((logger).isInfoEnabled()) {                     \
        (logger).info((signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_EMERGT(logger, tid, signal, format, ...)    \
    if ((logger).isEmergEnabled()) {                             \
        (logger).emergt((tid), (signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_FATALT(logger, tid, signal, format, ...)    \
    if ((logger).isFatalEnabled()) {                             \
        (logger).fatalt((tid), (signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_ALERTT(logger, tid, signal, format, ...)    \
    if ((logger).isAlertEnabled()) {                             \
        (logger).alertt((tid), (signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_CRITT(logger, tid, signal, format, ...)    \
    if ((logger).isCritEnabled()) {                             \
        (logger).critt((tid), (signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_ERRORT(logger, tid, signal, format, ...)    \
    if ((logger).isErrorEnabled()) {                             \
        (logger).errort((tid), (signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_WARNT(logger, tid, signal, format, ...)    \
    if ((logger).isWarnEnabled()) {                             \
        (logger).warnt((tid), (signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_NOTICET(logger, tid, signal, format, ...)    \
    if ((logger).isNoticeEnabled()) {                             \
        (logger).noticet((tid), (signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_INFOT(logger, tid, signal, format, ...)    \
    if ((logger).isInfoEnabled()) {                             \
        (logger).infot((tid), (signal), (format), __VA_ARGS__); \
    }

#ifdef FORKED_NO_LOG_DEBUG
#define FORKED_LOG_DEBUG(logger, format, ...) /**/
#define S_FORKED_LOG_DEBUG(signal, logger, format, ...) /**/
#else

#define FORKED_LOG_DEBUG(logger, format, ...)  \
    if ((logger).isDebugEnabled()) {           \
        (logger).debug((format), __VA_ARGS__); \
    }

#define FORKED_LOG_DEBUGT(logger, tid, format, ...)    \
    if ((logger).isInfoEnabled()) {                    \
        (logger).debugt((tid), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_DEBUG(logger, signal, format, ...)  \
    if ((logger).isDebugEnabled()) {                     \
        (logger).debug((signal), (format), __VA_ARGS__); \
    }

#define S_FORKED_LOG_DEBUGT(logger, tid, signal, format, ...)    \
    if ((logger).isInfoEnabled()) {                              \
        (logger).debugt((tid), (signal), (format), __VA_ARGS__); \
    }
#endif  // !NO_LOG_DEBUG

#define FORKED_LOG_THROW(logger, EXCEPTION)                                                   \
    {                                                                                         \
        if ((logger).isProdMode()) {                                                          \
            (logger).turnLogFacilitiesIntoInfoMode();                                         \
            FORKED_LOG_INFO((logger),                                                         \
                            "%s",                                                             \
                            "Switching Log Facility into INFO mode due to thrown exception"); \
        }                                                                                     \
        throw(EXCEPTION);                                                                     \
    }

#define FORKED_LOG_RETHROW(logger)                                                            \
    {                                                                                         \
        if ((logger).isProdMode()) {                                                          \
            (logger).turnLogFacilitiesIntoInfoMode();                                         \
            FORKED_LOG_INFO((logger),                                                         \
                            "%s",                                                             \
                            "Switching Log Facility into INFO mode due to thrown exception"); \
        }                                                                                     \
        throw;                                                                                \
    }

#ifdef FORKED_LOGGER_ACCESS_CALL
#define GL_FORKED_LOG_THROW(EXCEPTION) FORKED_LOG_THROW((FORKED_LOGGER_ACCESS_CALL), (EXCEPTION))
#define GL_FORKED_LOG_RETHROW() FORKED_LOG_RETHROW((FORKED_LOGGER_ACCESS_CALL))

#define GL_FORKED_START_DAEMONIZE_PARENT(flag) FORKED_START_DAEMONIZE_PARENT((FORKED_LOGGER_ACCESS_CALL), (flag))
#define GL_FORKED_COMPLETE_DAEMONIZE_PARENT(flag) FORKED_COMPLETE_DAEMONIZE_PARENT((FORKED_LOGGER_ACCESS_CALL), (flag))
#define GL_FORKED_COMPLETE_DAEMONIZE_CHILD(flag) FORKED_COMPLETE_DAEMONIZE_CHILD((FORKED_LOGGER_ACCESS_CALL), (flag))

#define GL_FORKED_BECOME_MESSAGE_PRODUCER_PARENT(flag) FORKED_BECOME_MESSAGE_PRODUCER_PARENT((FORKED_LOGGER_ACCESS_CALL), (flag))
#define GL_FORKED_BECOME_MESSAGE_PRODUCER_CHILD(flag) FORKED_BECOME_MESSAGE_PRODUCER_CHILD((FORKED_LOGGER_ACCESS_CALL), (flag))

#define GL_FORKED_LOG_EMERG(format, ...) FORKED_LOG_EMERG((FORKED_LOGGER_ACCESS_CALL), (format), __VA_ARGS__)
#define GL_FORKED_LOG_FATAL(format, ...) FORKED_LOG_FATAL((FORKED_LOGGER_ACCESS_CALL), (format), __VA_ARGS__)
#define GL_FORKED_LOG_ALERT(format, ...) FORKED_LOG_ALERT((FORKED_LOGGER_ACCESS_CALL), (format), __VA_ARGS__)
#define GL_FORKED_LOG_CRIT(format, ...) FORKED_LOG_CRIT((FORKED_LOGGER_ACCESS_CALL), (format), __VA_ARGS__)
#define GL_FORKED_LOG_ERROR(format, ...) FORKED_LOG_ERROR((FORKED_LOGGER_ACCESS_CALL), (format), __VA_ARGS__)
#define GL_FORKED_LOG_WARN(format, ...) FORKED_LOG_WARN((FORKED_LOGGER_ACCESS_CALL), (format), __VA_ARGS__)
#define GL_FORKED_LOG_NOTICE(format, ...) FORKED_LOG_NOTICE((FORKED_LOGGER_ACCESS_CALL), (format), __VA_ARGS__)
#define GL_FORKED_LOG_INFO(format, ...) FORKED_LOG_INFO((FORKED_LOGGER_ACCESS_CALL), (format), __VA_ARGS__)

#define GL_FORKED_LOG_EMERGT(tid, format, ...) FORKED_LOG_EMERGT((FORKED_LOGGER_ACCESS_CALL), (tid), (format), __VA_ARGS__)
#define GL_FORKED_LOG_FATALT(tid, format, ...) FORKED_LOG_FATALT((FORKED_LOGGER_ACCESS_CALL), (tid), (format), __VA_ARGS__)
#define GL_FORKED_LOG_ALERTT(tid, format, ...) FORKED_LOG_ALERTT((FORKED_LOGGER_ACCESS_CALL), (tid), (format), __VA_ARGS__)
#define GL_FORKED_LOG_CRITT(tid, format, ...) FORKED_LOG_CRITT((FORKED_LOGGER_ACCESS_CALL), (tid), (format), __VA_ARGS__)
#define GL_FORKED_LOG_ERRORT(tid, format, ...) FORKED_LOG_ERRORT((FORKED_LOGGER_ACCESS_CALL), (tid), (format), __VA_ARGS__)
#define GL_FORKED_LOG_WARNT(tid, format, ...) FORKED_LOG_WARNT((FORKED_LOGGER_ACCESS_CALL), (tid), (format), __VA_ARGS__)
#define GL_FORKED_LOG_NOTICET(tid, format, ...) FORKED_LOG_NOTICET((FORKED_LOGGER_ACCESS_CALL), (tid), (format), __VA_ARGS__)
#define GL_FORKED_LOG_INFOT(tid, format, ...) FORKED_LOG_INFOT((FORKED_LOGGER_ACCESS_CALL), (tid), (format), __VA_ARGS__)

#define GL_S_FORKED_LOG_EMERG(signal, format, ...) S_FORKED_LOG_EMERG((FORKED_LOGGER_ACCESS_CALL), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_FATAL(signal, format, ...) S_FORKED_LOG_FATAL((FORKED_LOGGER_ACCESS_CALL), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_ALERT(signal, format, ...) S_FORKED_LOG_ALERT((FORKED_LOGGER_ACCESS_CALL), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_CRIT(signal, format, ...) S_FORKED_LOG_CRIT((FORKED_LOGGER_ACCESS_CALL), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_ERROR(signal, format, ...) S_FORKED_LOG_ERROR((FORKED_LOGGER_ACCESS_CALL), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_WARN(signal, format, ...) S_FORKED_LOG_WARN((FORKED_LOGGER_ACCESS_CALL), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_NOTICE(signal, format, ...) S_FORKED_LOG_NOTICE((FORKED_LOGGER_ACCESS_CALL), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_INFO(signal, format, ...) S_FORKED_LOG_INFO((FORKED_LOGGER_ACCESS_CALL), (signal), (format), __VA_ARGS__)

#define GL_S_FORKED_LOG_EMERGT(tid, signal, format, ...) S_FORKED_LOG_EMERGT((FORKED_LOGGER_ACCESS_CALL), (tid), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_FATALT(tid, signal, format, ...) S_FORKED_LOG_FATALT((FORKED_LOGGER_ACCESS_CALL), (tid), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_ALERTT(tid, signal, format, ...) S_FORKED_LOG_ALERTT((FORKED_LOGGER_ACCESS_CALL), (tid), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_CRITT(tid, signal, format, ...) S_FORKED_LOG_CRITT((FORKED_LOGGER_ACCESS_CALL), (tid), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_ERRORT(tid, signal, format, ...) S_FORKED_LOG_ERRORT((FORKED_LOGGER_ACCESS_CALL), (tid), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_WARNT(tid, signal, format, ...) S_FORKED_LOG_WARNT((FORKED_LOGGER_ACCESS_CALL), (tid), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_NOTICET(tid, signal, format, ...) S_FORKED_LOG_NOTICET((FORKED_LOGGER_ACCESS_CALL), (tid), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_INFOT(tid, signal, format, ...) S_FORKED_LOG_INFOT((FORKED_LOGGER_ACCESS_CALL), (tid), (signal), (format), __VA_ARGS__)

#ifdef FORKED_NO_LOG_DEBUG
#define GL_FORKED_LOG_DEBUG(format, ...) /**/
#define GL_S_FORKED_LOG_DEBUG(signal, format, ...) /**/
#else
#define GL_FORKED_LOG_DEBUG(format, ...) FORKED_LOG_DEBUG((FORKED_LOGGER_ACCESS_CALL), (format), __VA_ARGS__)
#define GL_FORKED_LOG_DEBUGT(tid, format, ...) FORKED_LOG_DEBUGT((FORKED_LOGGER_ACCESS_CALL), (tid), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_DEBUG(signal, format, ...) S_FORKED_LOG_DEBUG((FORKED_LOGGER_ACCESS_CALL), (signal), (format), __VA_ARGS__)
#define GL_S_FORKED_LOG_DEBUGT(tid, signal, format, ...) S_FORKED_LOG_DEBUGT((FORKED_LOGGER_ACCESS_CALL), (tid), (signal), (format), __VA_ARGS__)
#endif  // !FORKED_NO_LOG_DEBUG

#else

#define GL_FORKED_LOG_THROW(EXCEPTION) static_assert(false, "Unable to use GL_FORKED_LOG_EMERG as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_RETHROW() static_assert(false, "Unable to use GL_FORKED_LOG_EMERG as FORKED_LOGGER_ACCESS_CALL macro is undefined")

#define GL_FORKED_START_DAEMONIZE_PARENT(flag) static_assert(false, "Unable to use GL_FORKED_START_DAEMONIZE_PARENT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_COMPLETE_DAEMONIZE_PARENT(flag) static_assert(false, "Unable to use GL_FORKED_COMPLETE_DAEMONIZE_PARENT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_COMPLETE_DAEMONIZE_CHILD(flag) static_assert(false, "Unable to use GL_FORKED_COMPLETE_DAEMONIZE_CHILD as FORKED_LOGGER_ACCESS_CALL macro is undefined")

#define GL_FORKED_BECOME_MESSAGE_PRODUCER_PARENT(flag) static_assert(false, "Unable to use GL_FORKED_BECOME_MESSAGE_PRODUCER_PARENT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_BECOME_MESSAGE_PRODUCER_CHILD(flag) static_assert(false, "Unable to use GL_FORKED_BECOME_MESSAGE_PRODUCER_CHILD as FORKED_LOGGER_ACCESS_CALL macro is undefined")

#define GL_FORKED_LOG_EMERG(format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_EMERG as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_FATAL(format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_FATAL as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_ALERT(format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_ALERT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_CRIT(format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_CRIT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_ERROR(format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_ERROR as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_WARN(format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_WARN as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_NOTICE(format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_NOTICE as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_INFO(format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_INFO as FORKED_LOGGER_ACCESS_CALL macro is undefined")

#define GL_FORKED_LOG_EMERGT(tid, format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_EMERGT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_FATALT(tid, format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_FATALT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_ALERTT(tid, format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_ALERTT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_CRITT(tid, format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_CRITT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_ERRORT(tid, format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_ERRORT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_WARNT(tid, format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_WARNT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_NOTICET(tid, format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_NOTICET as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_INFOT(tid, format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_INFOT as FORKED_LOGGER_ACCESS_CALL macro is undefined")

#define GL_S_FORKED_LOG_EMERG(signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_EMERG as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_FATAL(signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_FATAL as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_ALERT(signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_ALERT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_CRIT(signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_CRIT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_ERROR(signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_ERROR as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_WARN(signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_WARN as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_NOTICE(signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_NOTICE as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_INFO(signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_INFO as FORKED_LOGGER_ACCESS_CALL macro is undefined")

#define GL_S_FORKED_LOG_EMERGT(tid, signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_EMERGT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_FATALT(tid, signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_FATALT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_ALERTT(tid, signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_ALERTT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_CRITT(tid, signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_CRITT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_ERRORT(tid, signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_ERRORT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_WARNT(tid, signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_WARNT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_NOTICET(tid, signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_NOTICET as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_INFOT(tid, signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_INFOT as FORKED_LOGGER_ACCESS_CALL macro is undefined")

#ifdef FORKED_NO_LOG_DEBUG
#define GL_FORKED_LOG_DEBUG(format, ...) /**/
#define GL_FORKED_LOG_DEBUGT(tid, format, ...) /**/
#define GL_S_FORKED_LOG_DEBUG(signal, format, ...) /**/
#define GL_S_FORKED_LOG_DEBUGT(tid, signal, format, ...) /**/
#else
#define GL_FORKED_LOG_DEBUG(format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_DEBUG as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_FORKED_LOG_DEBUGT(tid, format, ...) static_assert(false, "Unable to use GL_FORKED_LOG_DEBUGT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_DEBUG(signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_DEBUG as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#define GL_S_FORKED_LOG_DEBUGT(tid, signal, format, ...) static_assert(false, "Unable to use GL_S_FORKED_LOG_DEBUGT as FORKED_LOGGER_ACCESS_CALL macro is undefined")
#endif  // ! FORKED_NO_LOG_DEBDEBUGUG

#endif  // !FORKED_LOGGER_ACCESS_CALL
