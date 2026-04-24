// File		:DBConnectionCfgTools.h
// Author	:Victor Kovalevich
// Created	:Thu Nov 12 23:20:11 2020
#pragma once
#include "Defender/Tools/Tools.h"
#include <filesystem>

namespace Defender {
namespace Tools {

//!
//! @ingroup xml_processing
//!
//! @struct DBConectionConfig
//!
//! @brief DB Connection Configuration
//!
//! @var DBConectionConfig::dbConnectionString_
//! DB Connection string to be used by DB Client API to interact with a database
//!
struct DBConectionConfig {
    std::string dbConnectionString_;
};

//!
//! @ingroup xml_processing
//!
//! @brief Extract DB Connection Configuration from an XML configuration file
//!
//! @details This routine is intended to prepare DB Connection Configuration data
//!          instance by using of XML tree extracted from a configuration file;
//!          can throw an exception if processed `cfgTree` is corrupted/contains
//!          improper values/some of options are missing
//!
//! @see @ref Defender::Tools::processConfiguration
//!
//! @param[in] cfgFileName processed XML file name (used to compose diagnostic
//!                        messages)
//! @param[in] cfgTree     root node of configuration data extracted from
//!                        `cfgFileName` file
//! @param[out] configuration data structure to be populated with extracted
//!                           options
//!
void extractDBConectionConfiguration(const std::filesystem::path& cfgFileName,
                                     const Defender::Tools::ConfigTree_t& cfgTree,
                                     DBConectionConfig& configuration);

}  // namespace Tools
}  // namespace Defender
