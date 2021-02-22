// File		:ForkedLog.h
// Author	:Victor Kovalevich
// Created	:Tue Oct 27 14:26:11 +03 2020
#pragma once
#include "Defender/Common/Impl/ForkedLogInit.h"
#include "Defender/Common/Impl/ForkedLoggerBuilder.h"

//!
//! @defgroup forked_logger Fast logger based on split design (Forked Logger)
//!
//! @details Forked Logger is a fast lock-free log faclity with separate
//!          "Log Message Producee" amd "Log Message Consumer" parts running in
//!          different process contexts
//!
