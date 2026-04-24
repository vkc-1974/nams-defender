// File		:AppTools.cpp
// Author	:Victor Kovalevich
// Created	:Thu Nov 12 23:47:49 2020
#include "Defender/DefenderApp.h"
#include "Defender/Tools/AppTools.h"
#include "Defender/Common/ForkedLog.h"
#include <boost/exception/diagnostic_information.hpp>
#include <functional>
#include <filesystem>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace {

using DefenderApplicationSPtr_t = std::shared_ptr<DefenderApplication>;

void stopSignalHandler(DefenderApplicationSPtr_t pApp,
                       const boost::system::error_code& error,
                       int signalNumber) {
    GL_S_FORKED_LOG_WARNT(getTid(),
                          signalNumber,
                          "Signal [%d] has been just caught, NAMS Defender service is stopped running",
                          signalNumber);
    if (pApp) {
        pApp->stop();
    }
}

int run(const AppConfiguration& appCfg,
        const bool noDaemonize,
        const std::filesystem::path& pidFile) {
    boost::asio::io_context ioService;
    boost::asio::signal_set stopSignalSet(ioService);
    tid_t tid = getTid();
    try {
        auto pApp = std::make_shared<DefenderApplication>(ioService, appCfg);

        stopSignalSet.add(SIGTERM);
        if (noDaemonize) {
            stopSignalSet.add(SIGINT);
        }
        stopSignalSet.async_wait([=](const boost::system::error_code& error,
                                     int signalNumber) { stopSignalHandler(pApp,
                                                                           error,
                                                                           signalNumber); });
        pApp->start();

        ioService.run();
    } catch (const std::exception& excp) {
        GL_FORKED_LOG_FATALT(tid,
                             "STD exception due to occurred issue [%s] has been just caught, stop running",
                             excp.what());
        return NO_SUCCESS;
    } catch (const boost::exception& excp) {
        GL_FORKED_LOG_FATALT(tid,
                             "BOOST exception due to occurred issue [%s] has been just caught, stop running",
                             boost::diagnostic_information(excp).c_str());
        return NO_SUCCESS;
    } catch (...) {
        GL_FORKED_LOG_FATALT(tid,
                             "%s",
                             "Unexpected unknown exception has been just caught, stop running");
        return NO_SUCCESS;
    }

    return SUCCESS;
}

}  // namespace
namespace Defender {
namespace Tools {

int runApp(const AppConfiguration& appCfg,
           const bool noDaemonize,
           const std::filesystem::path& pidFile) {
    int res = SUCCESS;

    if (noDaemonize) {
        res = run(appCfg, noDaemonize, pidFile);
    } else {
        auto func = [&]() {
            return run(appCfg, noDaemonize, pidFile);
        };

        res = daemonize(func, pidFile);
    }

    return res;
}

}  // namespace Tools
}  // namespace Defender
