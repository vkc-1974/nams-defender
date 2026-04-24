// File		:Config.cpp
// Author	:Victor Kovalevich
// Created	:Wed Nov 11 22:31:24 2020
#include "Defender/Common/ForkedLog.h"
#include "Defender/Tools/Impl/Config.h"
#include <boost/exception/diagnostic_information.hpp>
#include <format>
#include <filesystem>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;
using namespace Defender::Tools::Impl;
using namespace Defender::Tools::Impl::Configuration;

namespace Defender {
namespace Tools {
namespace Impl {

bool strToBool(const std::string& value) {
    if (value == Values::Yes || value == Values::True) {
        return true;
    } else if (value == Values::No || value == Values::False) {
        return false;
    }
    auto error = std::format("Unable to interpret the value [{}] as boolean",
                             value);
    GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
}

}  // namespace Impl

void processConfiguration(const std::filesystem::path& cfgFileName,
                          const ConfigProcessorList_t& cfgProcessorList) {
    std::ifstream in(cfgFileName.string().c_str());
    if (!in.good() || !in.is_open()) {
        auto error = std::format("Unable to open [{}] XML configuration file",
                                 cfgFileName.string());
        GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
    }
    try {
        boost::property_tree::ptree cfgTree;
        boost::property_tree::read_xml(in, cfgTree);
        for (auto cfgProcessor: cfgProcessorList) {
            cfgProcessor(cfgTree);
        }
    } catch (const std::exception& excp) {
        auto error = std::format("Unable to read and parse XML configuration file [{}] "
                                 "due to STD exception [{}] thrown",
                                 cfgFileName.string(),
                                 excp.what());
        GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
    } catch (const boost::exception& excp) {
        auto error = std::format("Unable to read and parse XML configuration file [{}] "
                                 "due to BOOST exception [{}] thrown",
                                 cfgFileName.string(),
                                 boost::diagnostic_information(excp));
        GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
    }
}

}  // namespace Tools
}  // namespace Defender
