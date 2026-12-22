#include"message_tracking.hpp"


message_tracking::MessageTrackingOutcome message_tracking::valid(const std::uint64_t id, std::string_view msg){
    return MessageTrackingOutcome{
        eMessageTrackingValue::VALID,
        "Valid message, id: " + std::to_string(id) + ", [" + std::string(msg) + ']',
        id
    };
}

message_tracking::MessageTrackingOutcome message_tracking::duplicated(const std::uint64_t id, std::string_view msg){
    return MessageTrackingOutcome{
        eMessageTrackingValue::DUPLICATED,
        "Duplicated, id:" + std::to_string(id) + ", [" + std::string(msg) + ']',
        id
    };
}

message_tracking::MessageTrackingOutcome message_tracking::hole(const std::uint64_t id, const std::uint64_t size, std::string_view msg){
    return MessageTrackingOutcome{
        eMessageTrackingValue::HOLE,
        "Hole, id:" + std::to_string(id) + ", size:" + std::to_string(size) +", [" + std::string(msg) + ']',
        id
    };
}

std::string message_tracking::toString(eMessageTrackingValue code){
    switch(code){
        case eMessageTrackingValue::VALID: return "Valid";
        case eMessageTrackingValue::DUPLICATED: return "Duplicated";
        case eMessageTrackingValue::HOLE: return "Hole";
    }
    return "?";
}