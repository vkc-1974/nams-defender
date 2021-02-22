#!/usr/bin/env python3
import argparse
import socket
import sys
import test_sip_client
import logging
import time
import traceback
from test_sip_client import *

UDP = "udp"
TCP = "tcp"
Protocols = (UDP, TCP)
LocalHost = "localhost"

STATUS_OK = 0
STATUS_BAD_ARGS = 1
STATUS_RUNTIME_ERROR = 2

InviteMsg = \
"INVITE sip:001234567890@10.135.0.1:5060;user=phone SIP/2.0\r\n" \
"Via: SIP/2.0/{protocol} {src_addr}:{src_port}\r\n" \
"Via: SIP/2.0/UDP 10.135.0.12:5060;branch=z9hG4bKhye0bem20x.nx8hnt\r\n" \
"Max-Forwards: 70\r\n" \
"From: \"Calling User\" <sip:151@10.135.0.1:5060>;tag=m3l2hbp\r\n" \
"To: <sip:001234567890@10.135.0.1:5060;user=phone>\r\n" \
"Call-ID: ud04chatv9q@10.135.0.1\r\n" \
"CSeq: {cseq} INVITE\r\n" \
"Contact: <sip:151@10.135.0.12;line=12071>;+sip.instance=\"<urn:uuid:0d9a008d-0355-0024-0004-000276f3d664>\"\r\n" \
"Allow: INVITE, CANCEL, BYE, ACK, REGISTER, OPTIONS, REFER, SUBSCRIBE, NOTIFY, MESSAGE, INFO, PRACK, UPDATE\r\n" \
"Content-Disposition: session\r\n" \
"Supported: replaces,100rel\r\n" \
"User-Agent: Wildix W-AIR 03.55.00.24 9c7514340722 02:76:f3:d6:64\r\n" \
"Content-Type: application/sdp\r\n" \
"Content-Length: 1016\r\n" \
"\r\n" \
"v=0\r\n" \
"o=151 9655 9655 IN IP4 10.135.0.12\r\n" \
"s=-\r\n" \
"c=IN IP4 10.135.0.12\r\n" \
"t=0 0\r\n" \
"m=audio 50024 RTP/AVP 8 0 2 18\r\n" \
"a=rtpmap:8 PCMA/8000\r\n" \
"a=rtpmap:0 PCMU/8000\r\n" \
"a=rtpmap:2 G726-32/8000/1\r\n" \
"a=rtpmap:18 G729/8000\r\n" \
"a=ptime:20\r\n" \
"a=maxptime:80\r\n" \
"a=sendrecv\r\n" \
"a=rtcp:50025\r\n" \
"v=0\r\n" \
"o=151 9655 9655 IN IP4 10.135.0.12\r\n" \
"s=-\r\n" \
"c=IN IP4 10.135.0.12\r\n" \
"t=0 0\r\n" \
"m=audio 50024 RTP/AVP 8 0 2 18\r\n" \
"a=rtpmap:8 PCMA/8000\r\n" \
"a=rtpmap:0 PCMU/8000\r\n" \
"a=rtpmap:2 G726-32/8000/1\r\n" \
"a=rtpmap:18 G729/8000\r\n" \
"a=ptime:20\r\n" \
"a=maxptime:80\r\n" \
"a=sendrecv\r\n" \
"a=rtcp:50025\r\n" \
"v=0\r\n" \
"o=151 9655 9655 IN IP4 10.135.0.12\r\n" \
"s=-\r\n" \
"c=IN IP4 10.135.0.12\r\n" \
"t=0 0\r\n" \
"m=audio 50024 RTP/AVP 8 0 2 18\r\n" \
"a=rtpmap:8 PCMA/8000\r\n" \
"a=rtpmap:0 PCMU/8000\r\n" \
"a=rtpmap:2 G726-32/8000/1\r\n" \
"a=rtpmap:18 G729/8000\r\n" \
"a=ptime:20\r\n" \
"a=maxptime:80\r\n" \
"a=sendrecv\r\n" \
"a=rtcp:50025\r\n" \
"v=0\r\n" \
"o=151 9655 9655 IN IP4 10.135.0.12\r\n" \
"s=-\r\n" \
"c=IN IP4 10.135.0.12\r\n" \
"t=0 0\r\n" \
"m=audio 50024 RTP/AVP 8 0 2 18\r\n" \
"a=rtpmap:8 PCMA/8000\r\n" \
"a=rtpmap:0 PCMU/8000\r\n" \
"a=rtpmap:2 G726-32/8000/1\r\n" \
"a=rtpmap:18 G729/8000\r\n" \
"a=ptime:20\r\n" \
"a=maxptime:80\r\n" \
"a=sendrecv\r\n" \
"a=rtcp:50025\r\n"

def checkArgs(args):
    protocol = args.protocol
    sourceHosts = args.sourceHosts
    sourcePorts = args.sourcePorts
    destHosts = args.destHosts
    destPorts = args.destPorts
    msgNumber = args.msgNumber
    msgSendDelay = args.msgSendDelay
    if sourceHosts is None:
        logging.error("Source Hosts are missing")
        return STATUS_BAD_ARGS
    if sourcePorts is None:
        logging.error("Source Ports are missing")
        return STATUS_BAD_ARGS
    if destHosts is None:
        logging.error("Destination Hosts are missing")
        return STATUS_BAD_ARGS
    if destPorts is None:
        logging.error("Destination Ports are missing")
        return STATUS_BAD_ARGS
    if len(sourceHosts) != len(sourcePorts):
        logging.error("The nuber of passed Source Hosts and Ports must be equal")
        return STATUS_BAD_ARGS
    if len(destHosts) != len(destPorts):
        logging.error("The nuber of passed Destination Hosts and Ports must be equal")
        return STATUS_BAD_ARGS
    if msgNumber is None:
        logging.error("Message Number is missing")
        return STATUS_BAD_ARGS
    if msgSendDelay is None:
        logging.error("Message Send Delay is missing")
        return STATUS_BAD_ARGS
    return STATUS_OK

def createSocket(protocol, sourceHost, sourcePort, destHost, destPort, key):
    logging.debug("Create [{}] socket".format(key))
    bindAddr = None
    if not sourceHost is None and not sourcePort is None:
        bindAddr = (sourceHost, sourcePort)
    if protocol == UDP:
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        if not bindAddr is None:
            sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            logging.debug("Bind socket to {}".format(bindAddr))
            sock.bind(bindAddr)
    elif protocol == TCP:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        if not bindAddr is None:
            sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            logging.debug("Bind socket to [{}]".format(bindAddr))
            sock.bind(bindAddr)
        connectAddr = (destHost, destPort)
        logging.debug("Connect to [{}]".format(connectAddr))
        sock.connect(connectAddr)
    return sock

def sendTCPRequests(args, msgTemplate):
    protocol = args.protocol
    destHosts = args.destHosts
    destPorts = args.destPorts
    sourceHosts = args.sourceHosts
    sourcePorts = args.sourcePorts
    mtu = args.mtu
    msgNumber = args.msgNumber
    msgSendDelay = args.msgSendDelay
    skipResponse = args.skipResponse
    dropConnection = args.dropConnection
    sources = [x for x in zip(sourceHosts, sourcePorts)]
    destinations = [x for x in zip(destHosts, destPorts)]
    # print(sources)
    i = 0
    j = 0
    msgIdx = 0
    sockets = {}
    for msgIdx in range(msgNumber):
        srcAddr = sources[i]
        dstAddr = destinations[j]
        msg = msgTemplate.format(protocol = protocol,
                                 src_addr = srcAddr[0],
                                 src_port = srcAddr[1],
                                 cseq = msgIdx + 1)
        first = 0
        last = first + mtu
        if last > len(msg):
            last = len(msg)
        sock = None
        key = "{}:{}/{} -> {}:{}/{}".format(*srcAddr, protocol, *dstAddr, protocol)
        if dropConnection:
            sock = createSocket(protocol, *srcAddr, *dstAddr, key)
        else:
            if key in sockets:
                sock = sockets[key]
            else:
                sock = createSocket(protocol, *srcAddr, *dstAddr, key)
                sockets[key] = sock
        while first < len(msg):
            logging.debug("Send [{}] message chunk [{}:{}/{}] via [{}]".format(msgIdx + 1,
                                                                               first, last, len(msg),
                                                                               key))
            sock.send(msg[first:last].encode("ascii"))
            first += mtu
            last += mtu
            if last > len(msg):
                last = len(msg)
        i = (i + 1) % len(sources)
        j = (j + 1) % len(destinations)
        if not (skipResponse and dropConnection):
            receiveResponse(args, sock)
        if dropConnection:
            sock.close()
            logging.info("Close TCP channel [{}]".format(key))
        if msgSendDelay > 0:
            time.sleep(msgSendDelay/1000000.0)
    for (k, v) in sockets.items():
        v.close()
        logging.info("Close TCP channel [{}]".format(k))
    
def sendUDPRequests(args, msgTemplate):
    protocol = args.protocol
    destHosts = args.destHosts
    destPorts = args.destPorts
    sourceHosts = args.sourceHosts
    sourcePorts = args.sourcePorts
    mtu = args.mtu
    msgNumber = args.msgNumber
    msgSendDelay = args.msgSendDelay
    skipResponse = args.skipResponse
    dropConnection = args.dropConnection
    sources = [x for x in zip(sourceHosts, sourcePorts)]
    destinations = [x for x in zip(destHosts, destPorts)]
    # print(sources)
    i = 0
    j = 0
    msgIdx = 0
    sockets = {}
    for msgIdx in range(msgNumber):
        srcAddr = sources[i]
        dstAddr = destinations[j]
        msg = msgTemplate.format(protocol = protocol,
                                 src_addr = srcAddr[0],
                                 src_port = srcAddr[1],
                                 cseq = msgIdx + 1)
        first = 0
        last = first + mtu
        if last > len(msg):
            last = len(msg)
        sock = None
        key = "{}:{}/{}".format(*srcAddr, protocol)
        if dropConnection:
            sock = createSocket(protocol, *srcAddr, *dstAddr, key)
        else:
            if key in sockets:
                sock = sockets[key]
            else:
                sock = createSocket(protocol, *srcAddr, *dstAddr, key)
                sockets[key] = sock
        while first < len(msg):
            logging.debug("Send [{}] message chunk [{}:{}/{}] via "
                          "[{}] to [{}:{}/{}]".format(msgIdx + 1,
                                                      first, last, len(msg),
                                                      key,
                                                      *dstAddr, protocol))
            sock.sendto(msg[first:last].encode("ascii"), dstAddr)
            first += mtu
            last += mtu
            if last > len(msg):
                last = len(msg)
        i = (i + 1) % len(sources)
        j = (j + 1) % len(destinations)
        if not skipResponse:
            receiveResponse(args, sock)
        if dropConnection:
            sock.close()
            logging.info("Close UDP channel [{}:{}/{}]".format(srcAddr[0], srcAddr[1], protocol))
        if msgSendDelay > 0:
            time.sleep(msgSendDelay/1000000.0)
    for (k, v) in sockets.items():
        v.close()
        logging.info("Close UDP channel [{}]".format(k))

def receiveResponse(args, sock):
    protocol = args.protocol
    buffSize = 2048
    if protocol == UDP:
        data, addr = sock.recvfrom(buffSize)
        logging.debug("Received SIP response from [{}/{}]".format(addr, protocol))
    elif protocol == TCP:
        data = sock.recv(buffSize)
    logging.debug("Received [{}] byte length mesage:\n{}".format(len(data), data.decode("ascii")))

def run(args):
    protocol = args.protocol
    if protocol == TCP:
        sendTCPRequests(args, InviteMsg)
    elif protocol == UDP:
        sendUDPRequests(args, InviteMsg)
    return STATUS_OK

def main():
    print(test_sip_client)
    parser = argparse.ArgumentParser(description = "Test SIP client application",
                                     formatter_class = argparse.RawTextHelpFormatter,
                                     add_help = True)
    parser.add_argument("-p", "--protocol",
                        dest = "protocol",
                        metavar = "PROTOCOL",
                        choices = Protocols,
                        default = UDP,
                        help = ProocolHelp)
    parser.add_argument("-s", "--source-hosts",
                        dest = "sourceHosts",
                        nargs = "+",
                        metavar = "HOSTNAME/IP_ADDR",
                        type = str,
                        default = None,
                        help = SourceHostsHelp)
    parser.add_argument("-S", "--source-ports",
                        dest = "sourcePorts",
                        nargs = "+",
                        metavar = "PORT",
                        type = int,
                        default = None,
                        help = SourcePortsHelp)
    parser.add_argument("-d", "--dest-hosts",
                        dest = "destHosts",
                        nargs = "+",
                        metavar = "HOSTNAME/IP_ADDR",
                        type = str,
                        default = None,
                        help = DestHostsHelp)
    parser.add_argument("-D", "--dest-ports",
                        dest = "destPorts",
                        nargs = "+",
                        metavar = "PORT",
                        type = int,
                        default = None,
                        help = DestPortsHelp)
    parser.add_argument("-n", "--msg-number",
                        dest = "msgNumber",
                        metavar = "MSG_NUMBER",
                        type = int,
                        default = 1,
                        help = MsgNumberHelp)
    parser.add_argument("-t", "--msg-send-delay",
                        dest = "msgSendDelay",
                        metavar = "DELAY",
                        default = 0,
                        type = int,
                        help = MsgSendDelayHelp)
    parser.add_argument("-m", "--mtu",
                        dest = "mtu",
                        metavar = "MTU",
                        default = 1000,
                        type = int,
                        help = MTUHelp)
    parser.add_argument("-r", "--skip-response",
                        dest = "skipResponse",
                        default = False,
                        action="store_true",
                        help = SkipResponseHelp)
    parser.add_argument("-c", "--drop-connection",
                        dest = "dropConnection",
                        default = False,
                        action="store_true",
                        help = DropConnectionHelp)

    logging.basicConfig(format='%(asctime)s %(levelname)s %(message)s', level=logging.DEBUG)
    args = parser.parse_args()
    print(args)
    # return 0
    if len(sys.argv) == 1:
        parser.print_help()
        return STATUS_BAD_ARGS
    res = STATUS_BAD_ARGS
    try:
        if checkArgs(args) == STATUS_OK:
            res = run(args)
        else:
            logging.error("Improper/unsupported parameter passed")
        logging.info("Application compltetes running with [{0}] state".format(res))
    except Exception:
        print("Unable to run due to occurred issue:", file=sys.stderr)
        traceback.print_exc(file=sys.stderr)
        res = STATUS_RUNTIME_ERROR
    return res

if __name__ == "__main__":
    # execute only if run as a script
    sys.exit(main())
