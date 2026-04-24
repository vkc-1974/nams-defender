// File		:Tools.h
// Author	:Victor Kovalevich
// Created	:Wed Nov 11 19:14:05 2020
#pragma once
#include "Defender/Common/Types.h"
#include <boost/property_tree/xml_parser.hpp>
#include <list>
#include <functional>
#include <filesystem>

//!
//! @defgroup xml_processing XML processing routines
//!
//! @details Given routines are intended to process configuration files
//!          in XML format
//!

//!
//! @defgroup run_app Run an application routines
//!
//! @details Given routines are intended run an application as a daemon
//!

namespace Defender {
namespace Tools {

//!
//! @ingroup run_app
//!
//! @brief A general purpose functor implementing an application
//!
using AppFunction_t = std::function<int()>;

//!
//! @ingroup xml_processing
//!
//! @brief Configuration section (XML tag)
//!
using ConfigTree_t = boost::property_tree::ptree;

//!
//! @ingroup xml_processing
//!
//! @brief A function intended to process passed configuration file section
//!
using ConfigProcessor_t = std::function<void(const ConfigTree_t&)>;

//!
//! @ingroup xml_processing
//!
//! @brief A list of configuration section processors
//!
using ConfigProcessorList_t = std::list<ConfigProcessor_t>;

//!
//! @ingroup xml_processing
//!
//! @brief Process a configuration file in XML format
//!
//! @details This routine opens passed XML file, find a root node and
//!          process it by using of Section Processors passed in
//!          `processConfiguration`; can throw an exception if passed
//!          file is corrupted or support invalid/improper/unsupported kinds
//!          of the data
//!
//! @param[in] cfgFileName XML configuration file
//! @param[in] cfgProcessorList a list of Section Processors used to process
//!                             specific configuration sections
//! @see
//!      * @ref Defender::Tools::extractForkedLoggerConfiguration
//!      * @ref Defender::Tools::extractDBConectionConfiguration
//!      * @ref Defender::Tools::extractSIPProcessorConfiguration
//!
void processConfiguration(const std::filesystem::path& cfgFileName,
                          const ConfigProcessorList_t& cfgProcessorList);

//!
//! @ingroup run_app
//!
//! @brief Run an application as a daemon
//!
//! @details This routines runs an application as a daemon
//!
//! @param[in] appFunction application functor to be staeted running
//! @param[in] pidFileName .pid file where started daemon puts its ID
//!                        (used to manage system services/daemons)
//!
//! @return an ineteger value to be returned into calling environment (shell)
//!
int daemonize(const AppFunction_t appFunction,
              const std::filesystem::path& pidFileName);

}  // namespace Tools
}  // namespace Defender
