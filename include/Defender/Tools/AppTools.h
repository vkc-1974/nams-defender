// File		:AppTools.h
// Author	:Victor Kovalevich
// Created	:Thu Nov 12 23:40:13 2020
#pragma once
#include "Defender/Tools/LogCfgTools.h"
#include "Defender/Tools/SIPProcessorCfgTools.h"
#include "Defender/Tools/DBConnectionCfgTools.h"
#include <filesystem>

//!
//! @defgroup defender_app Defender Application specific data structures and routines
//!
//! @details Data structures and routines NASM DEfender application consists of
//!

namespace Defender {
namespace Tools {

//!
//! @ingroup defender_app
//!
//! @brief NASM Defender Application configuration
//!
//! @details Data structure consists of:
//!          * Logger Configuration option container;
//!          * SIP Processor Configuration option container;
//!          * DB Connection Configuration option container;
//!
//!          Configuration options are read from XML file and kept in
//!          configuration containers enumerated above; running application
//!          uses them to set up proper run-time environment
//!
//! @var AppConfiguration::logCfg_
//! Logger Configuration option container
//!
//! @var AppConfiguration::listCfg_
//! SIP Processor Configuration option container
//!
//! @var AppConfiguration::dbCfg_
//! DB Connection Configuration option container;
//!
struct AppConfiguration {
    Defender::Tools::ForkedLoggerConfig logCfg_;
    Defender::Tools::SIPProcessorConfig listCfg_;
    Defender::Tools::DBConectionConfig dbCfg_;
};

//!
//! @ingroup defender_app
//!
//! @brief Set up NASM Defender Application run-time environment and start it
//!        running
//!
//! @details This function is passed run-time specification (configuration);
//!          set it up and runs the application
//!
//! @param[in] appCfg application configuration
//! @param[in] noDaemonize boolean flag used to specify if the application runs
//!                        as a usual application (`true`) or as a daemon (`false`)
//! @param[in] pidFile .pid file where process id (PID) of daemnised proesses is
//!                    put into (usually his one is used by system service manager)
//!
//! @return an integer value that is returns to calling environment (shell)

int runApp(const AppConfiguration& appCfg,
           const bool noDaemonize,
           const std::filesystem::path& pidFile);

}  // namespace Tools
}  // namespace Defender
