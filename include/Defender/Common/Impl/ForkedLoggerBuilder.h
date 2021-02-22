// File		:ForkedLoggerBuilder.h
// Author	:Victor Kovalevich
// Created	:Tue Nov  3 10:58:58 +03 2020
#pragma once
#include "Defender/Common/Impl/Types.h"
#include "Defender/Common/Impl/ForkedLogOStream.h"
#include "Defender/Common/Impl/ForkedLogFile.h"
#include "Defender/Common/Impl/ForkedLoggerWrapper.h"
#include "Defender/Common/Impl/ForkedLogInit.h"
#include <boost/preprocessor.hpp>
#include <iostream>

namespace Defender {
namespace Common {
namespace Impl {

//!
//! @ingroup forked_logger
//!
//! @brief Abstract Builder to create a logger instance (for internal use only)
//!
//! @tparam MessageLength max diagnostic message length
//! @param[in] createOnly Create Only flag
//! @param[in] destination destination type/value:
//!                        * `stdout` - standard output stream destination
//!                        * `stderr` - standard error stream destination
//!                        * a file name - a file destination
//! @param[in] logTraits logger options
//! @param[in] forkedLogTraits Forked Logger speciic options
//!
//! @return Forked Logger instance
//!
template <std::size_t MessageLength> Defender::Common::IForkedLoggerWrapperSPtr_t
buildForkedLoggerWrapper(const CreateOnly& createOnly,
                         const std::string& destination,
                         const Defender::Common::LogTraits& logTraits,
                         const Defender::Common::ForkedLogTraits& forkedLogTraits) {
    using ForkedLoggerSPtr_t = ForkedLoggerSPtr<MessageLength>;

    if (logTraits.options_.get<LogOptions::OptionEnum::OptionStream>()) {
        std::ostream* pStream = nullptr;

        if (destination == "stdout") {
            pStream = &std::cout;
        } else if (destination == "stderr") {
            pStream = &std::cerr;
        } else {
            std::ostringstream os;
            os << "Invalid stream destination passed: ["
               << destination
               << "]";
            throw std::runtime_error(os.str());
        }

        ForkedLoggerSPtr_t logger = createOStreamLogger<MessageLength>(logTraits,
                                                                       forkedLogTraits,
                                                                       getProcessCPUAffinityPolicyUnit(forkedLogTraits.cpuAffinityPolicy_,
                                                                                                       forkedLogTraits.cpuSet_),
                                                                       buildTimestampRepresentationUnit(logTraits.options_),
                                                                       *pStream);
        return createForkedLoggerWrapper(logger);
    }

    if (logTraits.options_.get<LogOptions::OptionEnum::OptionFile>()) {
        ForkedLoggerSPtr_t logger = createFileLogger<MessageLength>(logTraits,
                                                                    forkedLogTraits,
                                                                    getProcessCPUAffinityPolicyUnit(forkedLogTraits.cpuAffinityPolicy_,
                                                                                                    forkedLogTraits.cpuSet_),
                                                                    buildTimestampRepresentationUnit(logTraits.options_),
                                                                    destination);
        return createForkedLoggerWrapper(logger);
    }

    throw std::runtime_error("Could not extract Forked Logger Type from passed options");
}

}  // namespace Impl

//!
//! @ingroup forked_logger
//!
//! @brief Clean up Forked Logger run-time environment invoked when
//!        an application stops running
//!
//! @param[in] forkedLogTraits Forked Logger speciic options
//!
void cleanForkedLoggerEnv(const Defender::Common::ForkedLogTraits& forkedLogTraits);

//!
//! @ingroup forked_logger
//!
//! @brief Public used Abstract Builder to create a logger instance
//!
//! @param[in] destination destination type/value:
//!                        * `stdout` - standard output stream destination
//!                        * `stderr` - standard error stream destination
//!                        * a file name - a file destination
//! @param[in] logTraits logger options
//! @param[in] forkedLogTraits Forked Logger speciic options
//!
//! @return Forked Logger instance
//!
Defender::Common::IForkedLoggerWrapperSPtr_t
buildForkedLoggerWrapper(const std::string& destination,
                         const Defender::Common::LogTraits& logTraits,
                         const Defender::Common::ForkedLogTraits& forkedLogTraits);

}  // namespace Common
}  // namespace Defender
