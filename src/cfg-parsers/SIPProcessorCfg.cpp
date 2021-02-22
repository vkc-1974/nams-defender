// File		:SIPProcessorsCfgTools.cpp
// Author	:Victor Kovalevich
// Created	:Thu Nov 12 22:55:20 2020
#include "Defender/Common/ForkedLog.h"
#include "Defender/Tools/SIPProcessorCfgTools.h"
#include "Defender/Tools/Impl/Config.h"

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;
using namespace Defender::Tools::Impl;
using namespace Defender::Tools::Impl::Configuration;

namespace {
Protocol_t strToProtocol(const std::string& sProtocol) {
#ifdef PROTOCOL_DEFS
#ifdef PROTOCOL_DEF
#undef PROTOCOL_DEF
#define PROTOCOL_DEF(p, s)    \
    if (sProtocol == s) {     \
        return Protocol_t::p; \
    }
#endif  // PROTOCOL_DEF
    PROTOCOL_DEFS;
#endif  // PROTOCOL_DEFS
    return SIPProcessorConfig::DefaultProtocol;
}

}  // namespace

namespace Defender {
namespace Tools {

const std::size_t SIPProcessorConfig::DefaultNumber = 1;
const std::size_t SIPProcessorConfig::DefaulBufferLength = 1024;
const std::size_t SIPProcessorConfig::DefaultBufferPoolSize = 32;
const std::size_t SIPProcessorConfig::DefaultSocketReadBufferSize = 0;
const boost::posix_time::time_duration SIPProcessorConfig::DefaultRequestProcessingTimeout = boost::posix_time::microseconds(100);
const Protocol_t SIPProcessorConfig::DefaultProtocol = Protocol_t::UDP;

void extractSIPProcessorConfiguration(const boost::filesystem::path& cfgFileName,
                                      const ConfigTree_t& cfgTree,
                                      SIPProcessorConfig& cfg) {
    const ConfigTree_t::value_type root = cfgTree.front();
    cfg.number_ = getAttrValue<std::size_t>(root,
                                            Sections::SIPProcessor,
                                            Attributes::Number,
                                            SIPProcessorConfig::DefaultNumber);
    cfg.bufferLength_ = getAttrValue<std::size_t>(root,
                                                  Sections::SIPProcessor,
                                                  Attributes::BufferLength,
                                                  SIPProcessorConfig::DefaulBufferLength);
    cfg.bufferPoolSize_ = getAttrValue<std::size_t>(root,
                                                    Sections::SIPProcessor,
                                                    Attributes::BufferPoolSize,
                                                    SIPProcessorConfig::DefaultBufferPoolSize);
    cfg.requestProcessingTimeout_ = boost::posix_time::microseconds(getAttrValue<boost::int64_t>(root,
                                                                                                 Sections::SIPProcessor,
                                                                                                 Attributes::Timeout,
                                                                                                 SIPProcessorConfig::DefaultRequestProcessingTimeout.total_microseconds()));
    cfg.socketReadBufferSize_ = getAttrValue<std::size_t>(root,
                                                          Sections::SIPProcessor,
                                                          Attributes::SocketReadBufferSize,
                                                          SIPProcessorConfig::DefaultSocketReadBufferSize);

    const auto pSIPProcessorSection = root.second.find(Sections::SIPProcessor);

    if (pSIPProcessorSection == root.second.not_found()) {
        std::ostringstream os;
        os << "Section ["
           << Sections::SIPProcessor
           << "] is missing in ["
           << cfgFileName
           << "] configuration file";
        GL_FORKED_LOG_THROW(std::runtime_error(os.str()));
    }

    for (auto item = pSIPProcessorSection->second.find(Sections::Listener);
         item != pSIPProcessorSection->second.not_found();
         item++) {
        std::string ipv4 = getAttrValue<std::string>(*item, Attributes::IPv4);
        std::uint16_t port = getAttrValue<std::uint16_t>(*item, Attributes::Port);
        Protocol_t protocol = strToProtocol(getAttrValue2<std::string>(*item,
                                                                       Attributes::Protocol,
                                                                       toString(SIPProcessorConfig::DefaultProtocol)));
        cfg.bindPoints_.emplace_back(boost::asio::ip::make_address(ipv4), port, protocol);
    }
}

}  // namespace Tools
}  // namespace Defender
