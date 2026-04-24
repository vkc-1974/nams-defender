// File		:Daemonize.cpp
// Author	:Victor Kovalevich
// Created	:Wed Nov 11 19:53:20 2020
#include "Defender/Tools/Tools.h"
#include "Defender/Common/ForkedLog.h"
#include <boost/exception/diagnostic_information.hpp>
#include <exception>
#include <unistd.h>
#include <fstream>
#include <filesystem>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace Defender {
namespace Tools {
int daemonize(const AppFunction_t appFunction,
              const std::filesystem::path& pidFileName) {
    int retCode = SUCCESS;

    //
    // Remove pid file
    if (!pidFileName.empty()) {
        std::filesystem::remove(std::filesystem::absolute(pidFileName));
    }

    GL_FORKED_START_DAEMONIZE_PARENT(false);
    GL_FORKED_BECOME_MESSAGE_PRODUCER_PARENT(false);

    //
    // Daemonize the process
    if (daemon(0, 0) == 0) {
        GL_FORKED_COMPLETE_DAEMONIZE_CHILD(true);
        GL_FORKED_BECOME_MESSAGE_PRODUCER_CHILD(true);

        tid_t tid = getTid();

        try {
            //
            // Write pid into pid file
            if (!pidFileName.empty()) {
                std::ofstream pidFile(std::filesystem::absolute(pidFileName).string().c_str(),
                                      std::ofstream::out | std::ofstream::trunc);
                pidFile << getpid();
            }

            //
            // Update message producer PID for forked logger

            //
            // Start the process running
            retCode = appFunction();
        } catch (const std::exception& excp) {
            GL_FORKED_LOG_FATALT(tid,
                                 "Unexpected STD exception [%s][%s] has been cought, stop running",
                                 typeid(excp).name(),
                                 excp.what());
            retCode = NO_SUCCESS;
        } catch (const boost::exception& excp) {
            GL_FORKED_LOG_FATALT(tid,
                                 "Unexpected BOOST exception [%s][%s] has been cought, stop running",
                                 typeid(excp).name(),
                                 boost::diagnostic_information(excp).c_str());
            retCode = NO_SUCCESS;
        } catch (...) {
            GL_FORKED_LOG_FATALT(tid,
                                 "%s",
                                 "Unknown unexpected exception has been cought, stop running");
            retCode = NO_SUCCESS;
        }

        GL_FORKED_LOG_INFOT(tid,
                            "Daemon [%d] is stopping with exit code [%d]",
                            getpid(),
                            retCode);
        if (!pidFileName.empty()) {
            std::filesystem::remove(std::filesystem::absolute(pidFileName));
        }
    } else {
        GL_FORKED_COMPLETE_DAEMONIZE_PARENT(true);
        GL_FORKED_BECOME_MESSAGE_PRODUCER_PARENT(true);

        GL_FORKED_LOG_FATALT(getTid(),
                             "Unable to start daemonized process running due to occurred error: [%d][%s]",
                             errno,
                             strerror(errno));
        retCode = NO_SUCCESS;
    }

    return retCode;
}

}  // namespace Tools
}  // namespace Defender
