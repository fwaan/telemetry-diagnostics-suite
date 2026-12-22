#include"BaseMapSequenceTracker.hpp"

BaseMapSequenceTracker::BaseMapSequenceTracker(const IDeviceRegistryReader& registry){
    auto all = registry.findAll();
    if(all.has_value())
        for(const auto& d: all.value())
            for(const auto& s: d->getSensors())
                sequences.try_emplace(s->getKey());
}

std::optional<std::uint64_t> BaseMapSequenceTracker::getNext(const SensorKey& s_key) const{
    auto it = sequences.find(s_key);
    if(it == sequences.end())
        return std::nullopt;
    return it->second.next();
}

bool BaseMapSequenceTracker::removeSequence(const SensorKey& s_key){
    auto it = sequences.find(s_key);
    if(it == sequences.end())
        return false;
    sequences.erase(it);
    return true;
}

bool BaseMapSequenceTracker::resetSequence(const SensorKey& s_key){
    auto it = sequences.find(s_key);
    if(it == sequences.end())
        return false;
    it->second.reset();
    return true;
}
