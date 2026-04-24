// File		:ForkedLogInit.h
// Author	:Victor Kovalevich
// Created	:Tue Oct 27 18:01:44 +03 2020
#pragma once
#include "Defender/Common/Impl/ForkedLogOStream.h"
#include "Defender/Common/Impl/ForkedLogFile.h"
#include <filesystem>

namespace Defender {
namespace Common {

//!
//! @ingroup forked_logger
//!
//! @brief Create a Forked Logger instance intended to redirect diagnostic
//!        messages to a file
//!
//! @tparam MessageLength max length of a diagnostic message (in bytes)
//!
//! @param[in] logTraits logger options
//! @param[in] forkedLogTraits Forked Logger specific options
//! @param[in] cpuAffinityPolicy CPU Affinity Policy unit
//! @param[in] logFileName path to resulting log file
//! @param[in] perm access permissions applied to created shared memory
//!                 segment
//!
//! @return Forked Logger instance
//!
template <std::size_t MessageLength> Defender::Common::ForkedLoggerSPtr<MessageLength>
createFileLogger(const Defender::Common::LogTraits& logTraits,
                 const Defender::Common::ForkedLogTraits& forkedLogTraits,
                 const Defender::Common::IProcessCPUAffinityPolicyUnitSPtr_t& cpuAffinityPolicy,
                 const std::filesystem::path& logFileName,
                 const boost::interprocess::permissions& perm = boost::interprocess::permissions()) {
    return std::make_shared<typename Defender::Common::ForkedFileLoggerSPtr<MessageLength>::element_type>(logTraits,
                                                                                                          forkedLogTraits,
                                                                                                          cpuAffinityPolicy,
                                                                                                          logFileName,
                                                                                                          perm);
}

//!
//! @ingroup forked_logger
//!
//! @brief Create a Forked Logger instance intended to redirect diagnostic
//!        messages to a file
//!
//! @tparam MessageLength max length of a diagnostic message (in bytes)
//!
//! @param[in] logTraits logger options
//! @param[in] forkedLogTraits Forked Logger specific options
//! @param[in] cpuAffinityPolicy CPU Affinity Policy unit
//! @param[in] timestampRepresentationUnit Timestamp Representation Unit
//! @param[in] logFileName path to resulting log file
//! @param[in] perm access permissions applied to created shared memory
//!                 segment
//!
//! @return Forked Logger instance
//!
template <std::size_t MessageLength> Defender::Common::ForkedLoggerSPtr<MessageLength>
createFileLogger(const Defender::Common::LogTraits& logTraits,
                 const Defender::Common::ForkedLogTraits& forkedLogTraits,
                 const Defender::Common::IProcessCPUAffinityPolicyUnitSPtr_t& cpuAffinityPolicy,
                 const Defender::Common::ITimestampRepresentationUnitSPtr_t& timestampRepresentationUnit,
                 const std::filesystem::path& logFileName,
                 const boost::interprocess::permissions& perm = boost::interprocess::permissions()) {
    return std::make_shared<typename Defender::Common::ForkedFileLoggerSPtr<MessageLength>::element_type>(logTraits,
                                                                                                          forkedLogTraits,
                                                                                                          cpuAffinityPolicy,
                                                                                                          timestampRepresentationUnit,
                                                                                                          logFileName,
                                                                                                          perm);
}

//!
//! @ingroup forked_logger
//!
//! @brief Create a Forked Logger instance intended to redirect diagnostic
//!        messages into a stream
//!
//! @tparam MessageLength max length of a diagnostic message (in bytes)
//!
//! @param[in] logTraits logger options
//! @param[in] forkedLogTraits Forked Logger specific options
//! @param[in] cpuAffinityPolicy CPU Affinity Policy unit
//! @param[in] oStream stream instance to collect diagnostic messages
//! @param[in] perm access permissions applied to created shared memory
//!                 segment
//!
//! @return Forked Logger instance
//!
template <std::size_t MessageLength> Defender::Common::ForkedLoggerSPtr<MessageLength>
createOStreamLogger(const Defender::Common::LogTraits& logTraits,
                    const Defender::Common::ForkedLogTraits& forkedLogTraits,
                    const Defender::Common::IProcessCPUAffinityPolicyUnitSPtr_t& cpuAffinityPolicy,
                    std::ostream& oStream,
                    const boost::interprocess::permissions& perm = boost::interprocess::permissions()) {
    return std::make_shared<typename Defender::Common::ForkedOStreamLoggerSPtr<MessageLength>::element_type>(logTraits,
                                                                                                             forkedLogTraits,
                                                                                                             cpuAffinityPolicy,
                                                                                                             oStream,
                                                                                                             perm);
}

//!
//! @ingroup forked_logger
//!
//! @brief Create a Forked Logger instance intended to redirect diagnostic
//!        messages into a stream
//!
//! @tparam MessageLength max length of a diagnostic message (in bytes)
//!
//! @param[in] logTraits logger options
//! @param[in] forkedLogTraits Forked Logger specific options
//! @param[in] cpuAffinityPolicy CPU Affinity Policy unit
//! @param[in] timestampRepresentationUnit Timestamp Representation Unit
//! @param[in] oStream stream instance to collect diagnostic messages
//! @param[in] perm access permissions applied to created shared memory
//!                 segment
//!
//! @return Forked Logger instance
//!
template <std::size_t MessageLength> Defender::Common::ForkedLoggerSPtr<MessageLength>
createOStreamLogger(const Defender::Common::LogTraits& logTraits,
                    const Defender::Common::ForkedLogTraits& forkedLogTraits,
                    const Defender::Common::IProcessCPUAffinityPolicyUnitSPtr_t& cpuAffinityPolicy,
                    const Defender::Common::ITimestampRepresentationUnitSPtr_t& timestampRepresentationUnit,
                    std::ostream& oStream,
                    const boost::interprocess::permissions& perm = boost::interprocess::permissions()) {
    return std::make_shared<typename Defender::Common::ForkedOStreamLoggerSPtr<MessageLength>::element_type>(logTraits,
                                                                                                             forkedLogTraits,
                                                                                                             cpuAffinityPolicy,
                                                                                                             timestampRepresentationUnit,
                                                                                                             oStream,
                                                                                                             perm);
}

}  // namespace Common
}  // namespace Defender
