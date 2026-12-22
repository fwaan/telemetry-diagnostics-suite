#include"Qos0SequenceTracker.hpp"

message_tracking::MessageTrackingOutcome Qos0SequenceTracker::check_(Sequence& s, const std::uint64_t i_seq){
    if(i_seq == s.next()){
        ++s;
        return message_tracking::valid(i_seq);
    }

    std::uint64_t hole = 0;
    do{
        hole++;
        ++s;
    }while(s.getCurr() != i_seq);
    
    return message_tracking::hole(i_seq, hole);
}


std::optional<message_tracking::MessageTrackingOutcome> Qos0SequenceTracker::checkMessage(const SensorKey& s_key, const std::uint64_t i_seq){
    auto it = sequences.find(s_key);
    if(it == sequences.end())
        return std::nullopt;

    return check_(it->second, i_seq);   
}