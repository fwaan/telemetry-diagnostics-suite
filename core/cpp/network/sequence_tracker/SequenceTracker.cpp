#include"SequenceTracker.hpp"


std::optional<message_tracking::MessageTrackingOutcome> SequenceTracker::checkMessage(const SensorKey& s_key, const std::uint64_t i_seq){
    auto it = sequences.find(s_key);
    if(it == sequences.end())
        return std::nullopt;
    
    message_tracking::MessageTrackingOutcome qos0 = Qos0SequenceTracker::checkMessage(s_key, i_seq).value();
    if(qos0.value != message_tracking::eMessageTrackingValue::VALID)
        return qos0;

    message_tracking::MessageTrackingOutcome qos1 = Qos1SequenceTracker::checkMessage(s_key, i_seq).value();
    
    return qos1;
}