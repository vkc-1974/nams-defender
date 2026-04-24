NAMS Defender Daemon POC (Proof of Concept) {#mainpage}
===========================================

[TOC]

# Introduction

NAMS Defender is planned to be used as a part of NAMS Firefly CS communication
platform. It is a part of froud detecting sub-system.
NAMS Defender is a daemon that listens inbound SIP INVITE requests and makes
a ddecision if the call can go on or should be rejected.

# Installation

Please consult INSTALL file to get known how to build NAMS Defender software.

# Supported options

NAMS Defender application can be passed following options

```
  -h [ --help ]                         Show help
  -v [ --version ]                      Show version
  -c [ --config ] arg (="/etc/nams/defenderd/defenderd.xml.cfg")
                                        Application configuration file
  -p [ --pid ] arg (="/var/run/nams/defenderd/defenderd.pid")
                                        Application pid file
  -n [ --no-daemonize ]                 Run the application as an usual 
                                        application (not daemonize)
```

# Configuration

Default NAMS Defender service configuration file is

`/etc/nams/defenderd/xml.cfg.d/defenderd.xml.cfg`

For example:

```xml
<defender>
  <logger
      id="defenderd"
      type="file"
      truncate="n"
      clock="n"
      local_time="y"
      thread_id="y"
      priority="INFO"
      sh_mem_segment_name="defender-sh-mem-segment"
      msg_length="1024"
      queue_size="131072"
      flush_period="500"
      stop_signal="15"
      cpu_afinity="preset"
      cpus="5">/var/log/nams/defenderd/defenderd.log</logger>
  <sip-processor number="4" buffer_length="2048" buffer_pool_size="64" timeout="5000000" read_buffer="134217728">
    <listener ipv4="127.1.1.11" port="11100" protocol="udp"/>
    <listener ipv4="127.1.1.22" port="11200" protocol="udp"/>
    <listener ipv4="127.1.1.33" port="11300" protocol="udp"/>
    <listener ipv4="127.1.1.11" port="11100" protocol="tcp"/>
    <listener ipv4="127.1.1.22" port="11200" protocol="tcp"/>
    <listener ipv4="127.1.1.33" port="11300" protocol="tcp"/>
  </sip-processor>
  <db-connection>postgresql://user:secret@localhost/otherdb</db-connection>
</defender>
```

This is an XML file consting of following sections:

* defender - root tag

* defender/logger - fast logger configuration

* defender/sip-processor - SIP processors specific options

* defender/db-connection - database connections options (will be used in future releases)

## Fast logger section

NAMS Defender uses fast splitted logger facility based on asynchronous model:

* message producer and message consumer runs in separate processes' context;

* message producer just consumes a diagnostic message and puts it to message
  consumer;

* message consumer is a periodic running process that collects posted
  diagnostic messages and puts them to a file (or a stream)

Supported attributes:

* id - a source application name;

* type - type of message destionation, supported values:
  * file - a file, log destination file name is extracted from `logger` tag
           value (see example above)
  * stdout - standard out stream
  * stderr - standard error stream

* truncate - boolean flag if destination file is truncated ("y") or
             appended ("n")

* clock - boolean flag if message timestanp is represented in clocks
          ("y') - `seconds.nanoseconds` sinthe the Epoch or in human readable
           format ("n")

* local_time - boolean flag if message tmestamp is represented in local time
               format ("y") or in UTC ("n")

* thread_id - boolean flag if message's source thread id is put into resulting
              log ("y") or is missed ("n")

* priority - max log detalization level; following values are supported
             * DEBUG
             * INFO
             * NOTICE
             * WARN
             * ERROR / PROD
             * CRIT
             * ALERT
             * FATAL
             * EMERG

* sh_mem_segment_name - name of system wide accessible shared memory segment name
                       (used for fast interprcess communications)
                       
                       **NOTE:** the segment may keep present in the system if NAMS
                                 Defender service stops running abnormally (e.g. the
                                 appliation crashed); in such the case please examine
                                 `/dev/shm` directory and remove it manually; do not
                                 remove it when the application is running

* msg_length - max length of a diagnostic message; if a message is longer it is
               truncated; due to implementation specific following values are
               just supported:
               * 128
               * 256
               * 512
               * 1024
               * 2048
               * 4096
               * 8198

* queue_size - size of the queue used for interprocess communications to retransmit
               a diagnostic message from message producer to message consumer side;
               NOTE: passed value should be the power of 2!

* flush_period - period value in microseconds used by message consumer process to
                 get posted diagnostic messages and put them to log destination

* stop_signal - signal number used to stop message consumer process

* cpu_afinity - CPU affinity policy applied to message consumer process; following
                values are supported:
                * parent-process-inherited - inherit parent process affinity policy
                * any-apart-parent - use any CPU unit apart one where parent process
                                     is running
                * preset - use CPU units enumerated in `cpus` attribute

* cpus - comma separated list of CPU unit ids used to pin message consumer process on

## SIP processors section

Supported attributes:

* number - number of threads spawned to process inbound SIP requests (INVITE)

* buffer_length - size of a buffer instance used to receive a request, send
                  a response
                  
                  **NOTE:** please keep in mind that due to performance reasons received/sent
                            message should not be greter than a buffer; a buffer can contain
                            some messages (in other words it can be greater than expected
                            message size)

* buffer_pool_size - size of buffer pools where receive/send buffers are allocated from
                     (performance reasons)

* timeout - time period in microseconds used to receive/send messages

* read_buffer - socket read buffer size

### SIP listeners

Listener section (tag) allows to specify a communication channel to receive
a SIP request from; supported attributes:

* ipv4 - IPv4 address of network interface to bind the listener to

* port - UDP or TCP port number listener is waiting inbound request/connection
         requests on

* protocol - protocol type, following values are allowed:
             * udp - UDP/IP
             * tcp - TCP/IP

## Database section

`db-connection` tag contains a DB Connection string used to set up a connection
to a database (will be supported in future releases)

# Signal handling

NAMS Defender can be stopped due to following signals delivery:

* SIGTERM
* SIGINT (just in not daemonized mode)
