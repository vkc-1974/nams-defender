#!/bin/sh -f

APP_NAME="$0"
#TEST_CASES="1 1 1 1 2 2 2 2 4 4 4 4 8 8 8 8 16 16 16 16 20 20 20 20 24 24 24 24"
#TEST_CASES="16 16 16 16"
#TEST_CASES="20 20 20 20"
#TEST_CASES="24 24 24 24"
#TEST_CASES="1 1 1 1 2 2 2 2 4 4 4 4 8 8 8 8 16 16 16 16 20 20 20 20"
TEST_CASES="1 1 1 1 2 2 2 2 3 3 3 3 4 4 4 4 5 5 5 5 6 6 6 6 7 7 7 7 8 8 8 8"
#TEST_CASES="2 2 2 2 3 3 3 3 4 4 4 4"
#TEST_CASES="6 6 6 6 7 7 7 7 8 8 8 8"
## 2^20 
#QUEUE_SIZE=1048576
## 2^21
#QUEUE_SIZE=2097152
## 2^22
#QUEUE_SIZE=4194304
# 2^23
QUEUE_SIZE=8388608
## 2^24
#QUEUE_SIZE=16777216
## 2^25
#QUEUE_SIZE=33554432
## 2^26
#QUEUE_SIZE=67108864
#ITER_NUMBER=100000
#ITER_NUMBER=200000
#ITER_NUMBER=400000
ITER_NUMBER=500000

usage () {
    local APP_NAME="$1"
    echo "Usage:"
    echo "      ${APP_NAME} [benchmark-test-application] [log-destination-dir]"
}

if [ $# -ne 2 ]; then
    usage "${APP_NAME}"
    exit 1
fi

TEST_APP="$1"
LOG_DST_DIR="$2"

if [ ! -x "${TEST_APP}" ]; then
    usage "${APP_NAME}"
    exit 1
fi

if [ ! -d "${LOG_DST_DIR}" ]; then
    usage "${APP_NAME}"
    exit 1
fi

LOG_FILE="`basename \"${TEST_APP}\"`-`date +%Y-%m-%d_%H:%M:%S`.log"

rm -f "${LOG_FILE}"
touch "${LOG_FILE}"

echo "${LOG_FILE}"

for TH in ${TEST_CASES}
do
    CMD="${TEST_APP} --iterations ${ITER_NUMBER} --queue ${QUEUE_SIZE} --threads ${TH} --dir \"${LOG_DST_DIR}\""
    echo ">>>>>>>>>>>>>>>>>>>>" 2>&1 | tee -a "${LOG_FILE}"
    echo "${CMD}" 2>&1 | tee -a "${LOG_FILE}"
    echo ">>>>>>>>>>>>>>>>>>>>" 2>&1 | tee -a "${LOG_FILE}"
    env ${CMD} 2>&1 | tee -a "${LOG_FILE}"
    #
    # We need to wait for the resources are released
    echo "Waiting for 30 seconds until next test is started..." 2>&1 | tee -a "${LOG_FILE}"
    sleep 30
done
