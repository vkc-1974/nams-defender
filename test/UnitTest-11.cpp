// File		:UnitTest-10.cpp
// Author	:Victor Kovalevich
// Created	:Fri Nov 13 17:42:51 2020
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include "Defender/Tools/SIPParserUnit.h"
#include "Defender/Common/ForkedLog.h"
#include <boost/test/unit_test.hpp>
#include <functional>
#include <filesystem>

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace {
const std::chrono::nanoseconds testNanoseconds(10);
const std::filesystem::path CfgRootDir = TEST_DATA_DIR;

const std::string InviteMsg_01 =
    "INVITE sip:001234567890@10.135.0.1:5060;user=phone SIP/2.0\r\n"
    "Via: SIP/2.0/UDP 10.135.0.12:5060;branch=z9hG4bKhye0bem20x.nx8hnt\r\n"
    "Max-Forwards: 70\r\n"
    "From: \"Calling User\" <sip:151@10.135.0.1:5060>;tag=m3l2hbp\r\n"
    "To: <sip:001234567890@10.135.0.1:5060;user=phone>\r\n"
    "Call-ID: ud04chatv9q@10.135.0.1\r\n"
    "CSeq: 10691 INVITE\r\n"
    "Contact: <sip:151@10.135.0.12;line=12071>;+sip.instance=\"<urn:uuid:0d9a008d-0355-0024-0004-000276f3d664>\"\r\n"
    "Allow: INVITE, CANCEL, BYE, ACK, REGISTER, OPTIONS, REFER, SUBSCRIBE, NOTIFY, MESSAGE, INFO, PRACK, UPDATE\r\n"
    "Content-Disposition: session\r\n"
    "Supported: replaces,100rel\r\n"
    "User-Agent: Wildix W-AIR 03.55.00.24 9c7514340722 02:76:f3:d6:64\r\n"
    "Content-Type: application/sdp\r\n"
    "Content-Length: 254\r\n"
    "\r\n"
    "v=0\r\n"
    "o=151 9655 9655 IN IP4 10.135.0.12\r\n"
    "s=-\r\n"
    "c=IN IP4 10.135.0.12\r\n"
    "t=0 0\r\n"
    "m=audio 50024 RTP/AVP 8 0 2 18\r\n"
    "a=rtpmap:8 PCMA/8000\r\n"
    "a=rtpmap:0 PCMU/8000\r\n"
    "a=rtpmap:2 G726-32/8000/1\r\n"
    "a=rtpmap:18 G729/8000\r\n"
    "a=ptime:20\r\n"
    "a=maxptime:80\r\n"
    "a=sendrecv\r\n"
    "a=rtcp:50025\r\n";

const std::string InviteMsg_02 =
    "INVITE sip:36602@172.18.193.120:5060 SIP/2.0\r\n"
    "Via: SIP/2.0/UDP  172.18.193.98:5060\r\n"
    "From: <sip:172.18.193.98>;tag=27FB000-42E\r\n"
    "To: <sip:36602@172.18.193.120>\r\n"
    "Date: Mon, 01 Mar 1993 11:38:42 GMT\r\n"
    "Call-ID: 23970D87-155011CC-8009E835-18264FDE@172.18.193.98\r\n"
    "Supported: timer,100rel\r\n"
    "Min-SE: 1800\r\n"
    "Cisco-Guid: 0-0-0-0\r\n"
    "User-Agent: Cisco-SIPGateway/IOS-12.x\r\n"
    "Accept-Language: sd, zu, ln;q=0.123\r\n"
    "Allow: INVITE, OPTIONS, BYE, CANCEL, ACK, PRACK, COMET, Refer , SUBSCRIBE, NOTIFY, INFO\r\n"
    "CSeq: 101 INVITE\r\n"
    "Max-Forwards: 10\r\n"
    "Remote-Party-ID: <sip:172.18.193.98>;party=calling;screen=no;privacy=off\r\n"
    "Timestamp: 730985922\r\n"
    "Contact: <sip:172.18.193.98:5060>\r\n"
    "Expires: 300\r\n"
    "Allow-Events: telephone-event\r\n"
    "Content-Type: application/sdp\r\n"
    "Content-Length: 322\r\n"
    "\r\n"
    "v=0\r\n"
    "o=CiscoSystemsSIP-GW-UserAgent 5606 9265 IN IP4 172.18.193.98\r\n"
    "s=SIP Call\r\n"
    "c=IN IP4 172.18.193.98\r\n"
    "t=0 0\r\n"
    "m=audio 16434 RTP/AVP 18 100 101\r\n"
    "c=IN IP4 172.18.193.98\r\n"
    "a=rtpmap:18 G729/8000\r\n"
    "a=fmtp:18 annexb=no\r\n"
    "a=rtpmap:100 X-NSE/8000\r\n"
    "a=fmtp:100 192-194\r\n"
    "a=rtpmap:101 telephone-event/8000\r\n"
    "a=fmtp:101 0-16\r\n"
    "a=ptime:10\r\n";

class Fixture {
public:
    inline Fixture() {
        LogOptions logOptions;

        // logOptions.set<LogOptions::OptionEnum::OptionHumanReadableTimestamp>();
        logOptions.set<LogOptions::OptionEnum::OptionClockTimestamp>();
        // logOptions.set<LogOptions::OptionEnum::OptionLocalTime>();
        logOptions.set<LogOptions::OptionEnum::OptionStream>();
        // logOptions.set<LogOptions::OptionEnum::OptionProdMode>();

        LogTraits logTraits(LogSource, LogPriorityValue, logOptions);
        ForkedLogTraits forkedLogTraits(HostName, SharedMemorySegmentName);

        forkedLogTraits.messageLength_ = 2048;

        cleanForkedLoggerEnv(forkedLogTraits);

        IForkedLoggerWrapperSPtr_t logger = buildForkedLoggerWrapper(Destination,
                                                                     logTraits,
                                                                     forkedLogTraits);
        GlobalForkedLoggerManager::set(logger);
    }

private:
    static const std::string HostName;
    static const std::string SharedMemorySegmentNamePrefix;
    static const std::string SharedMemorySegmentName;
    static const std::string LogSource;
    static const std::string Destination;
    static const LogPriority LogPriorityValue;
};

const std::string Fixture::HostName = "localhost";
const std::string Fixture::SharedMemorySegmentNamePrefix = "unit-test-shared-memory-segment-";
const std::string Fixture::SharedMemorySegmentName = std::format("{}{}",
                                                                 Fixture::SharedMemorySegmentNamePrefix,
                                                                 getpid());
const std::string Fixture::LogSource = "unit-test-6";
const std::string Fixture::Destination = "stderr";
const LogPriority Fixture::LogPriorityValue = LogPriority::/*Info*/ Debug;

}  // namespace

#define CHECK_HEADER_1(MSG, HEADERS, HEADER, VALUE, BASE_ADDR)                     \
    {                                                                              \
        auto check = [&](const SIPRequestMessage::HeaderVector_t::value_type& p) { \
            return p.first.toString((BASE_ADDR)) == ((HEADER)) &&                  \
                p.second.toString((BASE_ADDR)) == ((VALUE));                       \
        };                                                                         \
        auto h = std::find_if((HEADERS).begin(),                                   \
                              (HEADERS).end(),                                     \
                              check);                                              \
        BOOST_REQUIRE(h != (HEADERS).end() &&                                      \
                      h->first.toString((BASE_ADDR)) == (HEADER) &&                \
                      h->second.toString((BASE_ADDR)) == (VALUE));                 \
    }

#define CHECK_HEADER_2(MSG, HEADERS, HEADER, VALUE, BASE_ADDR)                          \
    {                                                                                   \
        auto p = (MSG).findHeader((HEADER));                                            \
        BOOST_REQUIRE(p != nullptr && (HEADER) && p->toString((BASE_ADDR)) == (VALUE)); \
    }

#define CHECK_HEADERS_MSG_1(MSG, HEADERS, BASE_ADDR)                                                                                                              \
    CHECK_HEADER((MSG), (HEADERS), "Via", "SIP/2.0/UDP 10.135.0.12:5060;branch=z9hG4bKhye0bem20x.nx8hnt", (BASE_ADDR));                                           \
    CHECK_HEADER((MSG), (HEADERS), "Max-Forwards", "70", (BASE_ADDR));                                                                                            \
    CHECK_HEADER((MSG), (HEADERS), "From", "\"Calling User\" <sip:151@10.135.0.1:5060>;tag=m3l2hbp", (BASE_ADDR));                                                \
    CHECK_HEADER((MSG), (HEADERS), "To", "<sip:001234567890@10.135.0.1:5060;user=phone>", (BASE_ADDR));                                                           \
    CHECK_HEADER((MSG), (HEADERS), "Call-ID", "ud04chatv9q@10.135.0.1", (BASE_ADDR));                                                                             \
    CHECK_HEADER((MSG), (HEADERS), "CSeq", "10691 INVITE", (BASE_ADDR));                                                                                          \
    CHECK_HEADER((MSG), (HEADERS), "Contact", "<sip:151@10.135.0.12;line=12071>;+sip.instance=\"<urn:uuid:0d9a008d-0355-0024-0004-000276f3d664>\"", (BASE_ADDR)); \
    CHECK_HEADER((MSG), (HEADERS), "Allow", "INVITE, CANCEL, BYE, ACK, REGISTER, OPTIONS, REFER, SUBSCRIBE, NOTIFY, MESSAGE, INFO, PRACK, UPDATE", (BASE_ADDR));  \
    CHECK_HEADER((MSG), (HEADERS), "Content-Disposition", "session", (BASE_ADDR));                                                                                \
    CHECK_HEADER((MSG), (HEADERS), "Supported", "replaces,100rel", (BASE_ADDR));                                                                                  \
    CHECK_HEADER((MSG), (HEADERS), "User-Agent", "Wildix W-AIR 03.55.00.24 9c7514340722 02:76:f3:d6:64", (BASE_ADDR));                                            \
    CHECK_HEADER((MSG), (HEADERS), "Content-Type", "application/sdp", (BASE_ADDR));                                                                               \
    CHECK_HEADER((MSG), (HEADERS), "Content-Length", "254", (BASE_ADDR));

#define CHECK_HEADERS_MSG_2(MSG, HEADERS, BASE_ADDR)                                                                                          \
    CHECK_HEADER((MSG), (HEADERS), "Via", "SIP/2.0/UDP  172.18.193.98:5060", (BASE_ADDR));                                                    \
    CHECK_HEADER((MSG), (HEADERS), "From", "<sip:172.18.193.98>;tag=27FB000-42E", (BASE_ADDR));                                               \
    CHECK_HEADER((MSG), (HEADERS), "To", "<sip:36602@172.18.193.120>", (BASE_ADDR));                                                          \
    CHECK_HEADER((MSG), (HEADERS), "Date", "Mon, 01 Mar 1993 11:38:42 GMT", (BASE_ADDR));                                                     \
    CHECK_HEADER((MSG), (HEADERS), "Call-ID", "23970D87-155011CC-8009E835-18264FDE@172.18.193.98", (BASE_ADDR));                              \
    CHECK_HEADER((MSG), (HEADERS), "Supported", "timer,100rel", (BASE_ADDR));                                                                 \
    CHECK_HEADER((MSG), (HEADERS), "Min-SE", "1800", (BASE_ADDR));                                                                            \
    CHECK_HEADER((MSG), (HEADERS), "Cisco-Guid", "0-0-0-0", (BASE_ADDR));                                                                     \
    CHECK_HEADER((MSG), (HEADERS), "User-Agent", "Cisco-SIPGateway/IOS-12.x", (BASE_ADDR));                                                   \
    CHECK_HEADER((MSG), (HEADERS), "Accept-Language", "sd, zu, ln;q=0.123", (BASE_ADDR));                                                     \
    CHECK_HEADER((MSG), (HEADERS), "Allow", "INVITE, OPTIONS, BYE, CANCEL, ACK, PRACK, COMET, Refer , SUBSCRIBE, NOTIFY, INFO", (BASE_ADDR)); \
    CHECK_HEADER((MSG), (HEADERS), "CSeq", "101 INVITE", (BASE_ADDR));                                                                        \
    CHECK_HEADER((MSG), (HEADERS), "Max-Forwards", "10", (BASE_ADDR));                                                                        \
    CHECK_HEADER((MSG), (HEADERS), "Remote-Party-ID", "<sip:172.18.193.98>;party=calling;screen=no;privacy=off", (BASE_ADDR));                \
    CHECK_HEADER((MSG), (HEADERS), "Timestamp", "730985922", (BASE_ADDR));                                                                    \
    CHECK_HEADER((MSG), (HEADERS), "Contact", "<sip:172.18.193.98:5060>", (BASE_ADDR));                                                       \
    CHECK_HEADER((MSG), (HEADERS), "Expires", "300", (BASE_ADDR));                                                                            \
    CHECK_HEADER((MSG), (HEADERS), "Allow-Events", "telephone-event", (BASE_ADDR));                                                           \
    CHECK_HEADER((MSG), (HEADERS), "Content-Type", "application/sdp", (BASE_ADDR));                                                           \
    CHECK_HEADER((MSG), (HEADERS), "Content-Length", "322", (BASE_ADDR));

BOOST_AUTO_TEST_SUITE(Defender_Common_UnitTest_11)

BOOST_GLOBAL_FIXTURE(Fixture);

BOOST_AUTO_TEST_CASE(test_case_1) {
    SIPParserUnit sipParser;
    std::size_t processedSize = 0;
    SIPRequestMessage resMsg;
    SIPParserUnit::ParseState state = SIPParserUnit::ParseState::Error;
    const void* p = nullptr;

    state = sipParser.processChunk(boost::asio::buffer(p, 0),
                                   processedSize,
                                   resMsg);
    BOOST_REQUIRE(state == SIPParserUnit::ParseState::Error);
}

BOOST_AUTO_TEST_CASE(test_case_2) {
    SIPParserUnit sipParser;
    std::size_t processedSize = 0;
    SIPRequestMessage resMsg;
    SIPParserUnit::ParseState state = SIPParserUnit::ParseState::Error;

    GL_FORKED_LOG_INFO("%s", "Start parsing");
    const char* baseAddr = InviteMsg_01.c_str();
    state = sipParser.processChunk(boost::asio::buffer(baseAddr, InviteMsg_01.length()),
                                   processedSize,
                                   resMsg);
    GL_FORKED_LOG_INFO("%s", "Finish parsing");
    BOOST_REQUIRE(state == SIPParserUnit::ParseState::Ok);
    BOOST_REQUIRE(processedSize == InviteMsg_01.length());

    resMsg.setBuffer(boost::asio::buffer(baseAddr, InviteMsg_01.length()));

    const auto& r = resMsg.getRequest();

    BOOST_REQUIRE(r == true);
    BOOST_REQUIRE(r.method_.toString(baseAddr) == "INVITE");
    BOOST_REQUIRE(r.uri_.toString(baseAddr) == "sip:001234567890@10.135.0.1:5060;user=phone");
    BOOST_REQUIRE(r.protocol_.toString(baseAddr) == "SIP/2.0");

    const auto& headers = resMsg.getHeaders();

#undef CHECK_HEADER
#define CHECK_HEADER(MSG, HEADERS, HEADER, VALUE, BASE_ADDR) CHECK_HEADER_1((MSG), (HEADERS), (HEADER), (VALUE), (BASE_ADDR))
    CHECK_HEADERS_MSG_1(resMsg, headers, baseAddr);

    BOOST_REQUIRE(headers.size() == 13);

    const auto& msgBody = resMsg.getMessageBody();

    BOOST_REQUIRE(msgBody.size() == 254);
    BOOST_REQUIRE(resMsg.getMessageSize() == 956);

#undef CHECK_HEADER
#define CHECK_HEADER(MSG, HEADERS, HEADER, VALUE, BASE_ADDR) CHECK_HEADER_2((MSG), (HEADERS), (HEADER), (VALUE), (BASE_ADDR))
    CHECK_HEADERS_MSG_1(resMsg, headers, baseAddr);
}

BOOST_AUTO_TEST_CASE(test_case_3) {
    SIPParserUnit sipParser;
    std::size_t processedSize = 0;
    SIPRequestMessage resMsg;
    SIPParserUnit::ParseState state = SIPParserUnit::ParseState::Error;

    const std::size_t part1 = 450;
    const std::size_t part2 = InviteMsg_01.length() - part1;

    const char* baseAddr = InviteMsg_01.c_str();

    state = sipParser.processChunk(boost::asio::buffer(baseAddr, part1),
                                   processedSize,
                                   resMsg);
    BOOST_REQUIRE(state == SIPParserUnit::ParseState::PartiallyParsed);

    state = sipParser.processChunk(boost::asio::buffer(baseAddr, part1 + part2),
                                   processedSize,
                                   resMsg);

    BOOST_REQUIRE(state == SIPParserUnit::ParseState::Ok);
    BOOST_REQUIRE(processedSize == InviteMsg_01.length());

    const auto& r = resMsg.getRequest();

    BOOST_REQUIRE(r == true);

    resMsg.setBuffer(boost::asio::buffer(baseAddr, InviteMsg_01.length()));

    BOOST_REQUIRE(r.method_.toString(baseAddr) == "INVITE");
    BOOST_REQUIRE(r.uri_.toString(baseAddr) == "sip:001234567890@10.135.0.1:5060;user=phone");
    BOOST_REQUIRE(r.protocol_.toString(baseAddr) == "SIP/2.0");

    const auto& headers = resMsg.getHeaders();

#undef CHECK_HEADER
#define CHECK_HEADER(MSG, HEADERS, HEADER, VALUE, BASE_ADDR) CHECK_HEADER_1((MSG), (HEADERS), (HEADER), (VALUE), (BASE_ADDR))
    CHECK_HEADERS_MSG_1(resMsg, headers, baseAddr);

    BOOST_REQUIRE(headers.size() == 13);

    const auto& msgBody = resMsg.getMessageBody();

    BOOST_REQUIRE(msgBody.size() == 254);
    BOOST_REQUIRE(resMsg.getMessageSize() == 956);

#undef CHECK_HEADER
#define CHECK_HEADER(MSG, HEADERS, HEADER, VALUE, BASE_ADDR) CHECK_HEADER_2((MSG), (HEADERS), (HEADER), (VALUE), (BASE_ADDR))
    CHECK_HEADERS_MSG_1(resMsg, headers, baseAddr);
}

BOOST_AUTO_TEST_CASE(test_case_4) {
    SIPParserUnit sipParser;
    std::size_t processedSize = 0;
    SIPRequestMessage resMsg;
    SIPParserUnit::ParseState state = SIPParserUnit::ParseState::Error;

    const std::size_t part1 = 120;
    const std::size_t part2 = 157;
    const std::size_t part3 = 234;
    const std::size_t part4 = 127;
    const std::size_t part5 = InviteMsg_01.length() - (part1 + part2 + part3 + part4);
    const char* baseAddr = InviteMsg_01.c_str();

    state = sipParser.processChunk(boost::asio::buffer(baseAddr, part1),
                                   processedSize,
                                   resMsg);
    BOOST_REQUIRE(state == SIPParserUnit::ParseState::PartiallyParsed);

    state = sipParser.processChunk(boost::asio::buffer(baseAddr, part1 + part2),
                                   processedSize,
                                   resMsg);
    BOOST_REQUIRE(state == SIPParserUnit::ParseState::PartiallyParsed);

    state = sipParser.processChunk(boost::asio::buffer(baseAddr, part1 + part2 + part3),
                                   processedSize,
                                   resMsg);
    BOOST_REQUIRE(state == SIPParserUnit::ParseState::PartiallyParsed);

    state = sipParser.processChunk(boost::asio::buffer(baseAddr, part1 + part2 + part3 + part4),
                                   processedSize,
                                   resMsg);
    BOOST_REQUIRE(state == SIPParserUnit::ParseState::PartiallyParsed);

    state = sipParser.processChunk(boost::asio::buffer(baseAddr, part1 + part2 + part3 + part4 + part5),
                                   processedSize,
                                   resMsg);

    BOOST_REQUIRE(state == SIPParserUnit::ParseState::Ok);
    BOOST_REQUIRE(processedSize == InviteMsg_01.length());

    const auto& r = resMsg.getRequest();

    resMsg.setBuffer(boost::asio::buffer(baseAddr, InviteMsg_01.length()));

    BOOST_REQUIRE(r == true);
    BOOST_REQUIRE(r.method_.toString(baseAddr) == "INVITE");
    BOOST_REQUIRE(r.uri_.toString(baseAddr) == "sip:001234567890@10.135.0.1:5060;user=phone");
    BOOST_REQUIRE(r.protocol_.toString(baseAddr) == "SIP/2.0");

    const auto& headers = resMsg.getHeaders();

#undef CHECK_HEADER
#define CHECK_HEADER(MSG, HEADERS, HEADER, VALUE, BASE_ADDR) CHECK_HEADER_1((MSG), (HEADERS), (HEADER), (VALUE), (BASE_ADDR))
    CHECK_HEADERS_MSG_1(resMsg, headers, baseAddr);

    BOOST_REQUIRE(headers.size() == 13);

    const auto& msgBody = resMsg.getMessageBody();

    BOOST_REQUIRE(msgBody.size() == 254);
    BOOST_REQUIRE(resMsg.getMessageSize() == 956);

#undef CHECK_HEADER
#define CHECK_HEADER(MSG, HEADERS, HEADER, VALUE, BASE_ADDR) CHECK_HEADER_2((MSG), (HEADERS), (HEADER), (VALUE), (BASE_ADDR))
    CHECK_HEADERS_MSG_1(resMsg, headers, baseAddr);
}

BOOST_AUTO_TEST_CASE(test_case_5) {
    SIPParserUnit sipParser;
    std::size_t processedSize = 0;
    SIPRequestMessage resMsg;
    SIPParserUnit::ParseState state = SIPParserUnit::ParseState::Error;

    GL_FORKED_LOG_INFO("%s", "Start parsing");
    const char* baseAddr = InviteMsg_02.c_str();
    state = sipParser.processChunk(boost::asio::buffer(baseAddr, InviteMsg_02.length()),
                                   processedSize,
                                   resMsg);
    GL_FORKED_LOG_INFO("%s", "Finish parsing");
    BOOST_REQUIRE(state == SIPParserUnit::ParseState::Ok);
    BOOST_REQUIRE(processedSize == InviteMsg_02.length());

    resMsg.setBuffer(boost::asio::buffer(baseAddr, InviteMsg_02.length()));

    const auto& r = resMsg.getRequest();

    BOOST_REQUIRE(r == true);
    BOOST_REQUIRE(r.method_.toString(baseAddr) == "INVITE");
    BOOST_REQUIRE(r.uri_.toString(baseAddr) == "sip:36602@172.18.193.120:5060");
    BOOST_REQUIRE(r.protocol_.toString(baseAddr) == "SIP/2.0");

    const auto& headers = resMsg.getHeaders();

#undef CHECK_HEADER
#define CHECK_HEADER(MSG, HEADERS, HEADER, VALUE, BASE_ADDR) CHECK_HEADER_1((MSG), (HEADERS), (HEADER), (VALUE), (BASE_ADDR))
    CHECK_HEADERS_MSG_2(resMsg, headers, baseAddr);

    BOOST_REQUIRE(headers.size() == 20);

    const auto& msgBody = resMsg.getMessageBody();

    BOOST_REQUIRE(msgBody.size() == 322);
    BOOST_REQUIRE(resMsg.getMessageSize() == InviteMsg_02.length());

#undef CHECK_HEADER
#define CHECK_HEADER(MSG, HEADERS, HEADER, VALUE, BASE_ADDR) CHECK_HEADER_2((MSG), (HEADERS), (HEADER), (VALUE), (BASE_ADDR))
    CHECK_HEADERS_MSG_2(resMsg, headers, baseAddr);
}

BOOST_AUTO_TEST_CASE(test_case_6) {
    SIPParserUnit sipParser;
    std::size_t processedSize = 0;
    std::size_t processedSize_01 = 0;
    std::size_t processedSize_02 = 0;
    SIPRequestMessage resMsg_01;
    SIPRequestMessage resMsg_02;
    SIPParserUnit::ParseState state_01 = SIPParserUnit::ParseState::Error;
    SIPParserUnit::ParseState state_02 = SIPParserUnit::ParseState::Error;
    std::string packet = InviteMsg_01 + InviteMsg_02;
    const char* baseAddr = packet.c_str();
    const char* baseAddr_01 = nullptr;
    const char* baseAddr_02 = nullptr;

    //
    // Parse message #01 from the packet
    GL_FORKED_LOG_INFO("%s", "Start parsing #1");
    auto buffer_01 = boost::asio::buffer(baseAddr, packet.length());
    state_01 = sipParser.processChunk(buffer_01,
                                      processedSize_01,
                                      resMsg_01);
    GL_FORKED_LOG_INFO("%s", "Finish parsing #1");

    BOOST_REQUIRE(state_01 == SIPParserUnit::ParseState::Ok);
    BOOST_REQUIRE(processedSize_01 == InviteMsg_01.length());

    baseAddr_01 = reinterpret_cast<const char*>(buffer_01.data());

    resMsg_01.setBuffer(boost::asio::buffer(baseAddr_01, processedSize_01));

    const auto& r_01 = resMsg_01.getRequest();

    BOOST_REQUIRE(r_01 == true);
    BOOST_REQUIRE(r_01.method_.toString(baseAddr) == "INVITE");
    BOOST_REQUIRE(r_01.uri_.toString(baseAddr) == "sip:001234567890@10.135.0.1:5060;user=phone");
    BOOST_REQUIRE(r_01.protocol_.toString(baseAddr) == "SIP/2.0");

    const auto& headers_01 = resMsg_01.getHeaders();

#undef CHECK_HEADER
#define CHECK_HEADER(MSG, HEADERS, HEADER, VALUE, BASE_ADDR) CHECK_HEADER_1((MSG), (HEADERS), (HEADER), (VALUE), (BASE_ADDR))
    CHECK_HEADERS_MSG_1(resMsg, headers_01, baseAddr_01);

    BOOST_REQUIRE(headers_01.size() == 13);

    const auto& msgBody_01 = resMsg_01.getMessageBody();

    BOOST_REQUIRE(msgBody_01.size() == 254);
    BOOST_REQUIRE(resMsg_01.getMessageSize() == InviteMsg_01.length());

#undef CHECK_HEADER
#define CHECK_HEADER(MSG, HEADERS, HEADER, VALUE, BASE_ADDR) CHECK_HEADER_2((MSG), (HEADERS), (HEADER), (VALUE), (BASE_ADDR))
    CHECK_HEADERS_MSG_1(resMsg_01, headers_01, baseAddr_01);

    //
    // Parse message #02 from the packet
    GL_FORKED_LOG_INFO("%s", "Start parsing #2");
    auto buffer_02 = boost::asio::buffer(baseAddr, packet.length()) + processedSize_01;
    processedSize_02 = 0;
    state_02 = sipParser.processChunk(buffer_02,
                                      processedSize_02,
                                      resMsg_02);
    GL_FORKED_LOG_INFO("%s", "Finish parsing #2");
    BOOST_REQUIRE(state_02 == SIPParserUnit::ParseState::Ok);
    BOOST_REQUIRE(processedSize_02 == InviteMsg_02.length());

    baseAddr_02 = reinterpret_cast<const char*>(buffer_02.data());
    resMsg_02.setBuffer(boost::asio::buffer(baseAddr_02, processedSize_02));

    const auto& r_02 = resMsg_02.getRequest();

    BOOST_REQUIRE(r_02 == true);
    BOOST_REQUIRE(r_02.method_.toString(baseAddr_02) == "INVITE");
    BOOST_REQUIRE(r_02.uri_.toString(baseAddr_02) == "sip:36602@172.18.193.120:5060");
    BOOST_REQUIRE(r_02.protocol_.toString(baseAddr_02) == "SIP/2.0");
}

BOOST_AUTO_TEST_SUITE_END()
