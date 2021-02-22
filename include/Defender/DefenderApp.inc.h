// File		:DefenderApp.inc.h
// Author	:Victor Kovalevich
// Created	:Thu Dec 24 19:38:07 2020

#pragma once

namespace Defender {
template <class SocketSPtr_t,
          class EndPointSPtr_t>
DefenderApplication::ParseResult_t DefenderApplication::parseBufferChunk(const SocketSPtr_t& ioSocket,
                                                                         const EndPointSPtr_t& peerEndPoint,
                                                                         const Defender::Tools::BufferSPtr_t& buffer,
                                                                         const std::size_t bufferSize,
                                                                         const std::size_t contentSize,
                                                                         std::size_t& bufferOffset,
                                                                         std::size_t& processedSize,
                                                                         std::size_t& lastMsgOffset,
                                                                         Defender::Tools::SIPRequestMessageSPtr_t& sipMsg,
                                                                         const char* connectionType) {
    DefenderApplication::ParseResult_t res = {Defender::Tools::SIPParserUnit::ParseState::Error, 0};

    auto& state = res.first;
    auto& extractedMsgNumber = res.second;

    const auto readBuffer = boost::asio::buffer(buffer.get(), contentSize);

    //
    // Process buffer in a loop to extract all messages collected
    while (processedSize < contentSize) {
        //
        // Note: parsedBuffer should be considered as a frame to packet content
        //       buffer to be parse at given iteration
        const auto parsedBuffer = readBuffer + processedSize;
        std::size_t bufferProcessedPartSize = 0;

        state = sipParser_.processChunk(parsedBuffer,
                                        bufferProcessedPartSize,
                                        *sipMsg);

        if (state == Defender::Tools::SIPParserUnit::ParseState::Error) {
            //
            // Wrong request processing

            // clang-format off
            GL_FORKED_LOG_ERROR("Unable to parse inbound SIP message received via [%s] communication from [%s:%hu]",
                                connectionType,
                                peerEndPoint->address().to_string().c_str(),
                                peerEndPoint->port());
            // clang-format on
            return res;
        }

        if (state == Defender::Tools::SIPParserUnit::ParseState::Ok) {
            //
            // Associate buffer with extracted message instance
            const std::size_t msgSize = processedSize - lastMsgOffset + bufferProcessedPartSize;
            sipMsg->setBuffer(buffer, lastMsgOffset, msgSize);

            //
            // Pass the message to a SIP message processor
            putMessage(sipMsg, peerEndPoint, ioSocket);

            //
            // Prepare to go on parsing
            lastMsgOffset += msgSize;
            processedSize = lastMsgOffset;

            //
            // Prepare another SIP message instance to be used on next iteration
            // if buffer end has not been reached yet
            if (processedSize < contentSize) {
                sipMsg = memoryPoolUnit_.reserveSIPRequestMessageSPtr();
            }
            extractedMsgNumber++;
        } else if (state == Defender::Tools::SIPParserUnit::ParseState::PartiallyParsed) {
            // clang-format off
            GL_FORKED_LOG_DEBUG("Unable to get another SIP message "
                                "from the buffer received via "
                                "[%s] communication from [%s:%hu] node",
                                connectionType,
                                peerEndPoint->address().to_string().c_str(),
                                peerEndPoint->port());
            // clang-format on

            processedSize += bufferProcessedPartSize;
            break;
        }
    }

    return res;
}

}  // namespace Defender
