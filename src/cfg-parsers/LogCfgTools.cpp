// File		:LogCfg.cpp
// Author	:Victor Kovalevich
// Created	:Wed Nov 11 19:17:30 2020
#include "Defender/Common/ForkedLog.h"
#include "Defender/Tools/LogCfgTools.h"
#include "Defender/Tools/Impl/Config.h"
#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/exception/diagnostic_information.hpp>
#include <format>
#include <filesystem>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;
using namespace Defender::Tools::Impl;
using namespace Defender::Tools::Impl::Configuration;

namespace {
using ForkedLogPriorityPair_t = std::pair<LogPriority, bool>;

const char* StdErrLoggerType = "stderr";
const char* StdOutLoggerType = "stdout";
const char* FileType = "file";

const char* DefaultCPUAffinityPolicyValue = "parent-process-inherited";

const ForkedLogPriorityPair_t& getForkedLogPriority(const std::string& sPriority,
                                                    const std::filesystem::path& cfgFileName) {
    using LogPriorityMap_t = std::unordered_map<std::string, ForkedLogPriorityPair_t>;

    static const LogPriorityMap_t LogPriorityMap =
        {{"PROD", {LogPriority::Error, true}},
         {"EMERG", {LogPriority::Emerg, false}},
         {"FATAL", {LogPriority::Fatal, false}},
         {"ALERT", {LogPriority::Alert, false}},
         {"CRIT", {LogPriority::Crit, false}},
         {"ERROR", {LogPriority::Error, false}},
         {"WARN", {LogPriority::Warn, false}},
         {"NOTICE", {LogPriority::Notice, false}},
         {"INFO", {LogPriority::Info, false}},
         {"DEBUG", {LogPriority::Debug, false}}};

    const auto item = LogPriorityMap.find(sPriority);
    if (item == LogPriorityMap.end()) {
        auto error = std::format("Unsupported/unknown log priority level: "
                                 "[{}] is absent in XML file [{}]",
                                 sPriority,
                                 cfgFileName.string());
        GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
    }
    return item->second;
}

CPUAffinityPolicy getCPUAffinityPolicy(const std::string& sValue,
                                       const std::filesystem::path& cfgFileName) {
    using CPUAffinityPolicyMap_t = std::unordered_map<std::string, CPUAffinityPolicy>;

    static const CPUAffinityPolicyMap_t CPUAffinityPolicyMap =
        {{DefaultCPUAffinityPolicyValue, CPUAffinityPolicy::InheritParentProcessPolicy},
         {"any-apart-parent", CPUAffinityPolicy::AnyApartParentProcessPolicy},
         {"preset", CPUAffinityPolicy::SetProcessCPUAffinityPolicy}};

    const auto item = CPUAffinityPolicyMap.find(sValue);
    if (item == CPUAffinityPolicyMap.end()) {
        auto error = std::format("Unsupported/unknown CPU affinity type: "
                                 "[{}] is absent in XML file [{}]",
                                 sValue,
                                 cfgFileName.string());
        GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
    }
    return item->second;
}

CPUSet_t getCPUSet(const std::string& sValue,
                   const std::filesystem::path& cfgFileName) {
    CPUSet_t res;
    if (!sValue.empty()) {
        std::vector<std::string> strs;
        boost::split(strs, sValue, boost::is_any_of(","));
        for (const std::string& sCPU: strs) {
            res.emplace(boost::lexical_cast<CPUSet_t::value_type>(sCPU));
        }
    }
    return res;
}

}  // namespace

namespace Defender {
namespace Tools {

void extractForkedLoggerConfiguration(const std::filesystem::path& cfgFileName,
                                      const std::string& hostName,
                                      const ConfigTree_t& cfgTree,
                                      ForkedLoggerConfig& cfg) {
    const ConfigTree_t::value_type root = cfgTree.front();
    const std::string loggerType = getAttrValue<std::string>(root,
                                                             Sections::Logger.data(),
                                                             Attributes::Type.data());
    if (loggerType == StdOutLoggerType) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionStream>();
        cfg.destination_ = StdOutLoggerType;
    } else if (loggerType == StdErrLoggerType) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionStream>();
        cfg.destination_ = StdErrLoggerType;
    } else if (loggerType == FileType) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionFile>();
        cfg.destination_ = getValue<std::string>(root,
                                                 Sections::Logger.data());
        if (strToBool(getAttrValue<std::string>(root,
                                                Sections::Logger.data(),
                                                Attributes::Truncate.data(),
                                                Values::No.data()))) {
            cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionFileTruncate>();
        } else {
            cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionFileAppend>();
        }
    } else {
        auto error = std::format("Invalid/unsupported forked logger type: "
                                 "[{}] in XML file [{}]",
                                 loggerType,
                                 cfgFileName.string());
        GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
    }

    const std::string priorityAttr = getAttrValue<std::string>(root,
                                                               Sections::Logger.data(),
                                                               Attributes::Priority.data());
    const ForkedLogPriorityPair_t& priority = getForkedLogPriority(priorityAttr,
                                                                   cfgFileName);
    cfg.logTraits_.logPriority_ = priority.first;
    if (priority.second) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionProdMode>();
    }
    if (strToBool(getAttrValue<std::string>(root,
                                            Sections::Logger.data(),
                                            Attributes::Clock.data(),
                                            Values::Yes.data()))) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionClockTimestamp>();
    } else {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionHumanReadableTimestamp>();
    }

    if (strToBool(getAttrValue<std::string>(root,
                                            Sections::Logger.data(),
                                            Attributes::LocalTime.data(),
                                            Values::No.data()))) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionLocalTime>();
    } else {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionUTCTime>();
    }

    if (strToBool(getAttrValue<std::string>(root,
                                            Sections::Logger.data(),
                                            Attributes::ThreadId.data(),
                                            Values::No.data()))) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionThreadID>();
    }

    cfg.logTraits_.logSource_ = getAttrValue<std::string>(root,
                                                          Sections::Logger.data(),
                                                          Attributes::Id.data());

    cfg.forkedLogTraits_.hostName_ = hostName;
    cfg.forkedLogTraits_.sharedMemorySegmentName_ = getAttrValue<std::string>(root,
                                                                              Sections::Logger.data(),
                                                                              Attributes::ShMemSegmentName.data());
    cfg.forkedLogTraits_.messageLength_ = getAttrValue<size_t>(root,
                                                               Sections::Logger.data(),
                                                               Attributes::MsgLength.data(),
                                                               ForkedLogTraits::DefaultMessageLength);
    cfg.forkedLogTraits_.messageQueueSize_ = getAttrValue<size_t>(root,
                                                                  Sections::Logger.data(),
                                                                  Attributes::QueueSize.data(),
                                                                  ForkedLogTraits::DefaultMessageQueueSize);
    cfg.forkedLogTraits_.flushPeriod_ = ForkedLogTraits::FlushPeriod_t(getAttrValue<size_t>(root,
                                                                                            Sections::Logger.data(),
                                                                                            Attributes::FlushPeriod.data(),
                                                                                            ForkedLogTraits::DefaulFlushPeriod.count()));
    cfg.forkedLogTraits_.stopSignal_ = getAttrValue<int>(root,
                                                         Sections::Logger.data(),
                                                         Attributes::StopSignal.data(),
                                                         ForkedLogTraits::DefaultStopSignal);
    cfg.forkedLogTraits_.cpuAffinityPolicy_ = getCPUAffinityPolicy(getAttrValue<std::string>(root,
                                                                                             Sections::Logger.data(),
                                                                                             Attributes::CPUAffinity.data(),
                                                                                             DefaultCPUAffinityPolicyValue),
                                                                   cfgFileName);
    cfg.forkedLogTraits_.cpuSet_ = getCPUSet(getAttrValue<std::string>(root,
                                                                       Sections::Logger.data(),
                                                                       Attributes::CPUs.data(),
                                                                       ""),
                                             cfgFileName);

    if (cfg.forkedLogTraits_.cpuAffinityPolicy_ == CPUAffinityPolicy::SetProcessCPUAffinityPolicy &&
        cfg.forkedLogTraits_.cpuSet_.empty()) {
        auto error = std::format("[{}] attribute is empty/missing even [{}] is [preset]",
                                 Attributes::CPUs,
                                 Attributes::CPUAffinity);
        GL_FORKED_LOG_THROW(std::runtime_error(std::move(error)));
    }

    cfg.forkedLogTraits_.idlePeriod_ = getAttrValue<size_t>(root,
                                                            Sections::Logger.data(),
                                                            Attributes::IdlePeriod.data(),
                                                            ForkedLogTraits::DefaultIdlePeriod);
}

}  // namespace Tools
}  // namespace Defender
