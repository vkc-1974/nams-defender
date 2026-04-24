// File		:SIPProcessorCfgTools.h
// Author	:Victor Kovalevich
// Created	:Thu Nov 12 23:13:36 2020
#pragma once
#include "Defender/Tools/Tools.h"
#include <vector>
#include <filesystem>

namespace Defender {
namespace Tools {

//!
//! @ingroup xml_processing
//!
//! @struct SIPProcessorConfig
//!
//! @brief SIP Processor Configuration
//!
//! @var SIPProcessorConfig::number_
//! number of SIP Processors to be set up
//!
//! @var SIPProcessorConfig::bufferLength_
//! the length (in bytes) of a buffer instance used for network communications
//!
//! @var SIPProcessorConfig::bufferPoolSize_
//! buffer pool size where buffers are allocated from
//!
//! @var SIPProcessorConfig::requestProcessingTimeout_
//! a timeout (in microseconds) used for network communications
//!
//! @var SIPProcessorConfig::socketReadBufferSize_
//! socket pool where socket instances are allocated from
//!
//! @var SIPProcessorConfig::bindPoints_
//! a list of TCP/UDP accept points which are listened by Defender application
//!
struct SIPProcessorConfig {
    using AddressDataVector_t = std::vector<Defender::Common::AddressData_t>;
    using TimeoutValue_t = std::chrono::microseconds;

    static constexpr std::size_t DefaultNumber = 1;
    static constexpr std::size_t DefaulBufferLength = 1024;
    static constexpr std::size_t DefaultBufferPoolSize = 32;
    static constexpr std::size_t DefaultSocketReadBufferSize = 0;
    static constexpr TimeoutValue_t DefaultRequestProcessingTimeout{100};
    static constexpr Defender::Common::Protocol_t DefaultProtocol = Defender::Common::Protocol_t::UDP;

    std::size_t number_;
    std::size_t bufferLength_;
    std::size_t bufferPoolSize_;
    TimeoutValue_t requestProcessingTimeout_;
    std::size_t socketReadBufferSize_;
    AddressDataVector_t bindPoints_;
};

//!
//! @ingroup xml_processing
//!
//! @brief Extract SIP Processors Configuration from an XML configuration file
//!
//! @details This routine is intended to prepare SIP Processors Configuration data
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
void extractSIPProcessorConfiguration(const std::filesystem::path& cfgFileName,
                                      const Defender::Tools::ConfigTree_t& cfgTree,
                                      SIPProcessorConfig& configuration);

}  // namespace Tools
}  // namespace Defender
