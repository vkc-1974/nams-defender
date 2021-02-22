// File		:Types.h
// Author	:Victor Kovalevich
// Created	:Tue Nov  3 11:00:52 +03 2020
#pragma once
#include "Defender/Common/Types.h"

namespace Defender {
namespace Common {
namespace Impl {

//!
//! @ingroup forked_logger
//!
//! @class CreateOnly
//!
//! @brief Data type used within Foked Loggel as an access mode option
//!        used by Message Producing and Message Consuming parts
//!
class CreateOnly {
public:
    CreateOnly() = default;
};

}  // namespace Impl
}  // namespace Common
}  // namespace Defender
