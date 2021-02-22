// File		:UDPPacketCollector.cpp
// Author	:Victor Kovalevich
// Created	:Wed Dec 16 17:52:39 2020
#include "Defender/UDPPacketCollector.h"

using namespace Defender;
using namespace Defender::Common;
using namespace Defender::Tools;

namespace Defender {

UDPCollectionData& UDPPacketCollector::get(const UDPPacketCollector::DataCollectionIterator_t item) {
    return item->second;
}

UDPPacketCollector::DataCollectionIterator_t UDPPacketCollector::lookUp(const UDPEndPoint_t& endPoint) {
    return dataCollection_.find(endPoint);
}

UDPPacketCollector::ConstDataCollectionIterator_t UDPPacketCollector::lookUp(const UDPEndPoint_t& endPoint) const {
    return dataCollection_.find(endPoint);
}

UDPPacketCollector::DataCollectionIterator_t UDPPacketCollector::end() {
    return dataCollection_.end();
}

void UDPPacketCollector::put(const UDPCollectionData& data) {
    if (data.endPoint_) {
        dataCollection_.emplace(*data.endPoint_, data);
    }
}

void UDPPacketCollector::erase(const UDPPacketCollector::DataCollectionIterator_t item,
                               const bool cancelTimers /*= true*/) {
    if (item != end()) {
        if (cancelTimers && item->second.timer_) {
            item->second.timer_->cancel();
        }
        dataCollection_.erase(item);
    }
}

void UDPPacketCollector::clean(const bool cancelTimers /*= true*/) {
    if (cancelTimers) {
        for (auto it = dataCollection_.begin(); it != dataCollection_.end(); it++) {
            if (it->second.timer_) {
                it->second.timer_->cancel();
            }
        }
    }
    dataCollection_.clear();
}

}  // namespace Defender
