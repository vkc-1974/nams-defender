// File		:LogCfg.cpp
// Author	:Victor Kovalevich
// Created	:Wed Nov 11 19:17:30 2020
#include "Defender/Common/ForkedLog.h"
#include "Defender/Tools/LogCfgTools.h"
#include "Defender/Tools/Impl/Config.h"
#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/exception/diagnostic_information.hpp>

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
                                                    const boost::filesystem::path& cfgFileName) {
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
        std::ostringstream os;
        os << "Unsupported/unknown log priority level: ["
           << sPriority
           << "] is absent in XML file ["
           << cfgFileName.string()
           << "]";
        GL_FORKED_LOG_THROW(std::runtime_error(os.str()));
    }
    return item->second;
}

CPUAffinityPolicy getCPUAffinityPolicy(const std::string& sValue,
                                       const boost::filesystem::path& cfgFileName) {
    using CPUAffinityPolicyMap_t = std::unordered_map<std::string, CPUAffinityPolicy>;

    static const CPUAffinityPolicyMap_t CPUAffinityPolicyMap =
        {{DefaultCPUAffinityPolicyValue, CPUAffinityPolicy::InheritParentProcessPolicy},
         {"any-apart-parent", CPUAffinityPolicy::AnyApartParentProcessPolicy},
         {"preset", CPUAffinityPolicy::SetProcessCPUAffinityPolicy}};

    const auto item = CPUAffinityPolicyMap.find(sValue);
    if (item == CPUAffinityPolicyMap.end()) {
        std::ostringstream os;
        os << "Unsupported/unknown CPU affinity type: ["
           << sValue
           << "] is absent in XML file ["
           << cfgFileName.string()
           << "]";
        GL_FORKED_LOG_THROW(std::runtime_error(os.str()));
    }
    return item->second;
}

CPUSet_t getCPUSet(const std::string& sValue,
                   const boost::filesystem::path& cfgFileName) {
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

void extractForkedLoggerConfiguration(const boost::filesystem::path& cfgFileName,
                                      const std::string& hostName,
                                      const ConfigTree_t& cfgTree,
                                      ForkedLoggerConfig& cfg) {
    const ConfigTree_t::value_type root = cfgTree.front();
    const std::string loggerType = getAttrValue<std::string>(root,
                                                             Sections::Logger,
                                                             Attributes::Type);
    if (loggerType == StdOutLoggerType) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionStream>();
        cfg.destination_ = StdOutLoggerType;
    } else if (loggerType == StdErrLoggerType) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionStream>();
        cfg.destination_ = StdErrLoggerType;
    } else if (loggerType == FileType) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionFile>();
        cfg.destination_ = getValue<std::string>(root,
                                                 Sections::Logger);
        if (strToBool(getAttrValue<std::string>(root,
                                                Sections::Logger,
                                                Attributes::Truncate,
                                                Values::No))) {
            cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionFileTruncate>();
        } else {
            cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionFileAppend>();
        }
    } else {
        std::ostringstream os;
        os << "Invalid/unsupported forked logger type: ["
           << loggerType
           << "] in XML file ["
           << cfgFileName.string()
           << "]";
        GL_FORKED_LOG_THROW(std::runtime_error(os.str()));
    }

    const ForkedLogPriorityPair_t& priority = getForkedLogPriority(getAttrValue<std::string>(root,
                                                                                             Sections::Logger,
                                                                                             Attributes::Priority),
                                                                   cfgFileName);
    cfg.logTraits_.logPriority_ = priority.first;
    if (priority.second) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionProdMode>();
    }
    if (strToBool(getAttrValue<std::string>(root,
                                            Sections::Logger,
                                            Attributes::Clock,
                                            Values::Yes))) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionClockTimestamp>();
    } else {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionHumanReadableTimestamp>();
    }

    if (strToBool(getAttrValue<std::string>(root,
                                            Sections::Logger,
                                            Attributes::LocalTime,
                                            Values::No))) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionLocalTime>();
    } else {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionUTCTime>();
    }

    if (strToBool(getAttrValue<std::string>(root,
                                            Sections::Logger,
                                            Attributes::ThreadId,
                                            Values::No))) {
        cfg.logTraits_.options_.set<LogOptions::OptionEnum::OptionThreadID>();
    }

    cfg.logTraits_.logSource_ = getAttrValue<std::string>(root,
                                                          Sections::Logger,
                                                          Attributes::Id);

    cfg.forkedLogTraits_.hostName_ = hostName;
    cfg.forkedLogTraits_.sharedMemorySegmentName_ = getAttrValue<std::string>(root,
                                                                              Sections::Logger,
                                                                              Attributes::ShMemSegmentName);
    cfg.forkedLogTraits_.messageLength_ = getAttrValue<size_t>(root,
                                                               Sections::Logger,
                                                               Attributes::MsgLength,
                                                               ForkedLogTraits::DefaultMessageLength);
    cfg.forkedLogTraits_.messageQueueSize_ = getAttrValue<size_t>(root,
                                                                  Sections::Logger,
                                                                  Attributes::QueueSize,
                                                                  ForkedLogTraits::DefaultMessageQueueSize);
    cfg.forkedLogTraits_.flushPeriod_ = boost::posix_time::microseconds(getAttrValue<size_t>(root,
                                                                                             Sections::Logger,
                                                                                             Attributes::FlushPeriod,
                                                                                             ForkedLogTraits::DefaulFlushPeriod.total_microseconds()));
    cfg.forkedLogTraits_.stopSignal_ = getAttrValue<int>(root,
                                                         Sections::Logger,
                                                         Attributes::StopSignal,
                                                         ForkedLogTraits::DefaultStopSignal);
    cfg.forkedLogTraits_.cpuAffinityPolicy_ = getCPUAffinityPolicy(getAttrValue<std::string>(root,
                                                                                             Sections::Logger,
                                                                                             Attributes::CPUAffinity,
                                                                                             DefaultCPUAffinityPolicyValue),
                                                                   cfgFileName);
    cfg.forkedLogTraits_.cpuSet_ = getCPUSet(getAttrValue<std::string>(root,
                                                                       Sections::Logger,
                                                                       Attributes::CPUs,
                                                                       ""),
                                             cfgFileName);

    if (cfg.forkedLogTraits_.cpuAffinityPolicy_ == CPUAffinityPolicy::SetProcessCPUAffinityPolicy &&
        cfg.forkedLogTraits_.cpuSet_.empty()) {
        std::ostringstream os;
        os << "["
           << Attributes::CPUs
           << "] attribute is empty/missing even ["
           << Attributes::CPUAffinity
           << "] is [preset]";
        GL_FORKED_LOG_THROW(std::runtime_error(os.str()));
    }

    cfg.forkedLogTraits_.idlePeriod_ = getAttrValue<size_t>(root,
                                                            Sections::Logger,
                                                            Attributes::IdlePeriod,
                                                            ForkedLogTraits::DefaultIdlePeriod);
}

}  // namespace Tools
}  // namespace Defender
