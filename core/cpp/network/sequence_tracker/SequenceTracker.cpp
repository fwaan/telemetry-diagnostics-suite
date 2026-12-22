#include"SequenceTracker.hpp"


std::optional<MessageTrackingOutcome> SequenceTracker::checkMessage(const SensorKey& s_key, const std::uint64_t i_seq){
    auto it = sequences.find(s_key);
    if(it == sequences.end())
        return std::nullopt;
    
    MessageTrackingOutcome qos0 = Qos0SequenceTracker::checkMessage(s_key, i_seq).value();
    if(qos0 != MessageTrackingOutcome::VALID)
        return qos0;

    MessageTrackingOutcome qos1 = Qos1SequenceTracker::checkMessage(s_key, i_seq).value();
    
    return qos1;
}