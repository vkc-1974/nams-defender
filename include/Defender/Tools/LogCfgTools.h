// File		:LogCfgTools.h
// Author	:Victor Kovalevich
// Created	:Wed Nov 11 20:09:54 2020
#pragma once
#include "Defender/Common/ForkedLog.h"
#include "Defender/Tools/Tools.h"
#include <filesystem>

namespace Defender {
namespace Tools {

//!
//! @ingroup xml_processing
//!
//! @struct ForkedLoggerConfig
//!
//! @brief Forked Logger Configuration
//!
//! @var ForkedLoggerConfig::logTraits_
//! logger traits
//!
//! @var ForkedLoggerConfig::forkedLogTraits_
//! Forked Logger specific traits
//!
//! @var ForkedLoggerConfig::destination_
//! log destination; can be
//! * a file name - logging into a file)
//! * *stdout* - logging into a standard output stream
//! * *stderr* - logging into a standard error stream
//!
struct ForkedLoggerConfig {
    Defender::Common::LogTraits logTraits_;
    Defender::Common::ForkedLogTraits forkedLogTraits_;
    std::string destination_;
};

//!
//! @ingroup xml_processing
//!
//! @brief Extract Forked Logger Configuration from an XML configuration file
//!
//! @details This routine is intended to prepare Forked Logger Configuration data
//!          instance by using of XML tree extracted from a configuration file;
//!          can throw an exception if processed `cfgTree` is corrupted/contains
//!          improper values/some of options are missing
//!
//! @see @ref Defender::Tools::processConfiguration
//!
//! @param[in] cfgFileName processed XML file name (used to compose diagnostic
//!                        messages)
//! @param[in] hostName    name of the host where application is running (used by
//!                        Forked Logger to prepare log diagnostic messages)
//! @param[in] cfgTree     root node of configuration data extracted from
//!                        `cfgFileName` file
//! @param[out] configuration data structure to be populated with extracted
//!                           options
//!
void extractForkedLoggerConfiguration(const std::filesystem::path& cfgFileName,
                                      const std::string& hostName,
                                      const Defender::Tools::ConfigTree_t& cfgTree,
                                      ForkedLoggerConfig& configuration);

}  // namespace Tools
}  // namespace Defender
