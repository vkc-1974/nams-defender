// File		:DBConnectionCfgTools.cpp
// Author	:Victor Kovalevich
// Created	:Thu Nov 12 22:55:20 2020
#include "Defender/Tools/DBConnectionCfgTools.h"
#include "Defender/Tools/Impl/Config.h"
#include <filesystem>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;
using namespace Defender::Tools::Impl;
using namespace Defender::Tools::Impl::Configuration;

namespace {

}  // namespace

namespace Defender {
namespace Tools {

void extractDBConectionConfiguration(const std::filesystem::path& cfgFileName,
                                     const ConfigTree_t& cfgTree,
                                     DBConectionConfig& configuration) {
    const ConfigTree_t::value_type root = cfgTree.front();
    configuration.dbConnectionString_ = getValue<std::string>(root,
                                                              Sections::DBConnection.data());
}

}  // namespace Tools
}  // namespace Defender
