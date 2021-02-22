// File		:Config.cpp
// Author	:Victor Kovalevich
// Created	:Wed Nov 11 22:31:24 2020
#include "Defender/Common/ForkedLog.h"
#include "Defender/Tools/Impl/Config.h"
#include <boost/exception/diagnostic_information.hpp>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;
using namespace Defender::Tools::Impl;
using namespace Defender::Tools::Impl::Configuration;

namespace {

}

namespace Defender {
namespace Tools {
namespace Impl {

namespace Configuration {
const char* Sections::Logger = "logger";
const char* Sections::SIPProcessor = "sip-processor";
const char* Sections::DBConnection = "db-connection";
const char* Sections::Listener = "listener";

const char* Attributes::Type = "type";
const char* Attributes::Truncate = "truncate";
const char* Attributes::Priority = "priority";
const char* Attributes::Clock = "clock";
const char* Attributes::LocalTime = "local_time";
const char* Attributes::ThreadId = "thread_id";
const char* Attributes::Id = "id";
const char* Attributes::ShMemSegmentName = "sh_mem_segment_name";
const char* Attributes::MsgLength = "msg_length";
const char* Attributes::QueueSize = "queue_size";
const char* Attributes::FlushPeriod = "flush_period";
const char* Attributes::StopSignal = "stop_signal";
const char* Attributes::CPUAffinity = "cpu_afinity";
const char* Attributes::CPUs = "cpus";
const char* Attributes::Number = "number";
const char* Attributes::IPv4 = "ipv4";
const char* Attributes::Protocol = "protocol";
const char* Attributes::Port = "port";
const char* Attributes::BufferLength = "buffer_length";
const char* Attributes::BufferPoolSize = "buffer_pool_size";
const char* Attributes::Timeout = "timeout";
const char* Attributes::SocketReadBufferSize = "read_buffer";
const char* Attributes::IdlePeriod = "idle_period";

const char* Values::Yes = "y";
const char* Values::No = "n";
const char* Values::True = "true";
const char* Values::False = "false";

}  // namespace Configuration

bool strToBool(const std::string& value) {
    if (value == Values::Yes || value == Values::True) {
        return true;
    } else if (value == Values::No || value == Values::False) {
        return false;
    }
    std::ostringstream os;
    os << "Unable to interpret the value ["
       << value
       << "] as boolean";
    GL_FORKED_LOG_THROW(std::runtime_error(os.str()));
}

}  // namespace Impl

void processConfiguration(const boost::filesystem::path& cfgFileName,
                          const ConfigProcessorList_t& cfgProcessorList) {
    std::ifstream in(cfgFileName.string().c_str());
    if (!in.good() || !in.is_open()) {
        std::ostringstream os;
        os << "Unable to open ["
           << cfgFileName
           << "] XML configuration file";
        GL_FORKED_LOG_THROW(std::runtime_error(os.str()));
    }
    try {
        boost::property_tree::ptree cfgTree;
        boost::property_tree::read_xml(in, cfgTree);
        for (auto cfgProcessor: cfgProcessorList) {
            cfgProcessor(cfgTree);
        }
    } catch (const std::exception& excp) {
        std::ostringstream os;
        os << "Unable to read and parse XML configuration file ["
           << cfgFileName
           << "] due to thrown STD exception ["
           << excp.what()
           << "]";
        GL_FORKED_LOG_THROW(std::runtime_error(os.str()));
    } catch (const boost::exception& excp) {
        std::ostringstream os;

        os << "Unable to read and parse XML configuration file ["
           << cfgFileName
           << "] due to thrown BOOST exception ["
           << boost::diagnostic_information(excp)
           << "]";
        GL_FORKED_LOG_THROW(std::runtime_error(os.str()));
    }
}

}  // namespace Tools
}  // namespace Defender
