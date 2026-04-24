// File		:DefenderdMain.cpp
// Author	:Victor Kovalevich
// Created	:Thu Oct 22 14:27:59 2020
#include "Defender/Tools/AppTools.h"
#include "Defender/Common/ForkedLog.h"
#include <boost/program_options.hpp>
#include <boost/exception/diagnostic_information.hpp>
#include <iostream>
#include <unistd.h>
#include <filesystem>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

int main(const int argC, const char** argV) {
    namespace po = boost::program_options;
    namespace fs = std::filesystem;

    int retCode = SUCCESS;
    po::options_description options("NAMS Defender service options");
    bool noDaemonize = false;
    fs::path cfgFile;
    fs::path pidFile;

    // clang-format off
    options.add_options()
        ("help,h",
         "Show help")
        ("version,v",
         "Show version")
        ("config,c",
         po::value<fs::path>(&cfgFile)->default_value(DEFENDERD_CFG_FILE_PATH),
         "Application configuration file")
        ("pid,p",
         po::value<fs::path>(&pidFile)->default_value(DEFENDERD_PID_FILE_PATH),
         "Application pid file")
        ("no-daemonize,n",
         "Run the application as an usual application (not daemonize)");
    // clang-format on

    if (argC == 1) {
        std::cout << options << std::endl;
        return DISPLAY_HELP;
    }

    po::variables_map vm;
    char hostName[256];
    AppConfiguration appCfg;

    try {
        po::store(po::parse_command_line(argC, argV, options), vm);
        po::notify(vm);
        if (vm.count("help")) {
            std::cout << options << std::endl;
            return DISPLAY_HELP;
        }
        if (vm.count("version")) {
            std::cout << DEFENDERD_VERSION << std::endl;
            return DISPLAY_VERSION;
        }
        if (vm.count("no-daemonize")) {
            noDaemonize = true;
        }
        if (!vm.count("config")) {
            GL_FORKED_LOG_THROW(std::runtime_error("\"--config\" option is required but is missing"));
        }
        if (!noDaemonize && !vm.count("pid")) {
            GL_FORKED_LOG_THROW(std::runtime_error("\"--pid\" option is required but is missing"));
        }

        gethostname(hostName, sizeof(hostName));

        auto func_1 = [&](const ConfigTree_t& tree) {
            extractForkedLoggerConfiguration(cfgFile,
                                             hostName,
                                             tree,
                                             appCfg.logCfg_);
        };
        auto func_2 = [&](const ConfigTree_t& tree) {
            extractSIPProcessorConfiguration(cfgFile,
                                             tree,
                                             appCfg.listCfg_);
        };
        auto func_3 = [&](const ConfigTree_t& tree) {
            extractDBConectionConfiguration(cfgFile,
                                            tree,
                                            appCfg.dbCfg_);
        };

        processConfiguration(cfgFile, {func_1, func_2, func_3});
    } catch (const boost::program_options::error& expr) {
        std::cerr << "ERROR: "
                  << expr.what()
                  << std::endl;
        std::cerr << options
                  << std::endl;
        return ERROR_IN_COMMAND_LINE;
    } catch (const std::exception& expr) {
        std::cerr << "ERROR: "
                  << expr.what()
                  << std::endl;
        return ERROR_IN_COMMAND_LINE;
    }

    IForkedLoggerWrapperSPtr_t logger = buildForkedLoggerWrapper(appCfg.logCfg_.destination_,
                                                                 appCfg.logCfg_.logTraits_,
                                                                 appCfg.logCfg_.forkedLogTraits_);
    GlobalForkedLoggerManager::set(logger);

    int res = NO_SUCCESS;
    tid_t tid = getTid();

    try {
        res = runApp(appCfg, noDaemonize, pidFile);
    } catch (const std::exception& excp) {
        GL_FORKED_LOG_FATALT(tid,
                             "STD exception due to occurred issue [%s] has been just caught, stop running",
                             excp.what());
        res = NO_SUCCESS;
    } catch (const boost::exception& excp) {
        GL_FORKED_LOG_FATALT(tid,
                             "BOOST exception due to occurred issue [%s] has been just caught, stop running",
                             boost::diagnostic_information(excp).c_str());
        res = NO_SUCCESS;
    } catch (...) {
        GL_FORKED_LOG_FATALT(tid,
                             "%s",
                             "Unexpected unknown exception has been just caught, stop running");
        res = NO_SUCCESS;
    }

    GlobalForkedLoggerManager::reset();
    cleanForkedLoggerEnv(appCfg.logCfg_.forkedLogTraits_);

    return res;
}
