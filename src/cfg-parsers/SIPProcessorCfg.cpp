// File		:SIPProcessorsCfgTools.cpp
// Author	:Victor Kovalevich
// Created	:Thu Nov 12 22:55:20 2020
#include "Defender/Common/ForkedLog.h"
#include "Defender/Tools/SIPProcessorCfgTools.h"
#include "Defender/Tools/Impl/Config.h"
#include <format>
#include <filesystem>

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

void extractSIPProcessorConfiguration(const std::filesystem::path& cfgFileName,
                                      const ConfigTree_t& cfgTree,
                                      SIPProcessorConfig& cfg) {
    const ConfigTree_t::value_type root = cfgTree.front();
    cfg.number_ = getAttrValue<std::size_t>(root,
                                            Sections::SIPProcessor.data(),
                                            Attributes::Number.data(),
                                            SIPProcessorConfig::DefaultNumber);
    cfg.bufferLength_ = getAttrValue<std::size_t>(root,
                                                  Sections::SIPProcessor.data(),
                                                  Attributes::BufferLength.data(),
                                                  SIPProcessorConfig::DefaulBufferLength);
    cfg.bufferPoolSize_ = getAttrValue<std::size_t>(root,
                                                    Sections::SIPProcessor.data(),
                                                    Attributes::BufferPoolSize.data(),
                                                    SIPProcessorConfig::DefaultBufferPoolSize);
    cfg.requestProcessingTimeout_ = SIPProcessorConfig::TimeoutValue_t(getAttrValue<std::uint64_t>(root,
                                                                                                   Sections::SIPProcessor.data(),
                                                                                                   Attributes::Timeout.data(),
                                                                                                   SIPProcessorConfig::DefaultRequestProcessingTimeout.count()));
    cfg.socketReadBufferSize_ = getAttrValue<std::size_t>(root,
                                                          Sections::SIPProcessor.data(),
                                                          Attributes::SocketReadBufferSize.data(),
                                                          SIPProcessorConfig::DefaultSocketReadBufferSize);

    const auto pSIPProcessorSection = root.second.find(Sections::SIPProcessor.data());

    if (pSIPProcessorSection == root.second.not_found()) {
        auto error = std::format("Section [{}] is missing in [{}] configuration file",
                                 Sections::SIPProcessor,
                                 cfgFileName.string());
        GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
    }

    for (auto item = pSIPProcessorSection->second.find(Sections::Listener.data());
         item != pSIPProcessorSection->second.not_found();
         item++) {
        std::string ipv4 = getAttrValue<std::string>(*item,
                                                     Attributes::IPv4.data());
        std::uint16_t port = getAttrValue<std::uint16_t>(*item,
                                                         Attributes::Port.data());
        Protocol_t protocol = strToProtocol(getAttrValue2<std::string>(*item,
                                                                       Attributes::Protocol.data(),
                                                                       toString(SIPProcessorConfig::DefaultProtocol)));
        cfg.bindPoints_.emplace_back(boost::asio::ip::make_address(ipv4),
                                     port,
                                     protocol);
    }
}

}  // namespace Tools
}  // namespace Defender
