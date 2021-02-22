#!/usr/bin/env python3
ProocolHelp = """
Communication protocol:
* udp
* tcp
"""

SourceHostsHelp = """
A list of most names/IP addresses where messages are sent from
"""

SourcePortsHelp = """
A list of UDP/TCP port numbers where messages are sent from
"""

DestHostsHelp = """
Host name/IP addresses where messages are sent to
"""

DestPortsHelp = """
UDP/TCP port numbers where messages are sent to
"""

MsgNumberHelp = """
Number of messages to be sent
"""

MsgSendDelayHelp = """
Delay (in microseconds) between sent messages
"""

MTUHelp = """
Max number of bytes placed into a single sent packet
"""

SkipResponseHelp = """
Skip receiving SIP response (to run faster)
"""

DropConnectionHelp = """
Drop connection every time the request is sent to the service
"""
