#include"Qos1SequenceTracker.hpp"

MessageTrackingOutcome Qos1SequenceTracker::check_(Sequence& s, const std::uint64_t i_seq){
    if(i_seq < s.next())
        return MessageTrackingOutcome::DUPLICATED;
    ++s;
    return MessageTrackingOutcome::VALID;
}

std::optional<MessageTrackingOutcome> Qos1SequenceTracker::checkMessage(const SensorKey& s_key, const std::uint64_t i_seq){
    auto it = sequences.find(s_key);
    if(it == sequences.end())
        return std::nullopt;
    return check_(it->second, i_seq);
}