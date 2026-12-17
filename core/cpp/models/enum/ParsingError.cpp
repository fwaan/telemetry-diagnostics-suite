#include"ParsingError.hpp"

ParsingError::ErrorInfo&& ParsingError::ErrorInfo::at(std::string_view context){
    message += "In function [" + std::string(context) + "], ";
    return std::move(*this);
}

ParsingError::ErrorInfo&& ParsingError::ErrorInfo::origin(std::string_view topic){
    message += "On topic [" + std::string(topic) + "], ";
    return std::move(*this);
}

ParsingError::ErrorInfo&& ParsingError::ErrorInfo::msg(std::string_view message){
    this->message += '(' + std::string(message) + ") ";
    return std::move(*this);
}

ParsingError::ErrorInfo ParsingError::invalidJson(std::string_view malformed_json){
    return ErrorInfo(eValue::InvalidJson, "Received malformed json: " + std::string(malformed_json) + " ");
}

ParsingError::ErrorInfo ParsingError::missingField(std::string_view value){
    return ErrorInfo(eValue::MissingField, "Missing filed: " + std::string(value) + " in payload ");
}

ParsingError::ErrorInfo ParsingError::invalidType(std::string_view value, std::string_view expected, std::string_view actual){
    return ErrorInfo(eValue::InvalidType, "In field: " + std::string(value) + ", expected type: " + std::string(expected) + ", but got: " + std::string(actual) + " ");
}

ParsingError::ErrorInfo ParsingError::unitMismatch(std::string_view actual, std::string_view expected){
    return ErrorInfo(eValue::UnitMismatch, "Unit Mismatch, expected: " + std::string(expected) + ", but got: " + std::string(actual) + " ");
}

ParsingError::ErrorInfo ParsingError::unknownUnit(std::string_view unit){
    return ErrorInfo(eValue::UnknownSensor, "Unknown unit: " + std::string(unit) + " ");
}

ParsingError::ErrorInfo ParsingError::unknownSensor(std::string_view sensor){
    return ErrorInfo(eValue::UnknownSensor, "Request from unknown sensor: " + std::string(sensor) + " ");
}

ParsingError::ErrorInfo ParsingError::invalidTimeStamp(std::string_view time){
    return ErrorInfo(eValue::InvalidTimeStamp, "Request with invalid time stamp: " + std::string(time) + " ");
}

ParsingError::ErrorInfo ParsingError::deviceTopicMismatch(std::string_view device){
    return ErrorInfo(eValue::DeviceTopicMismatch, "device: " + std::string(device) + " writing on unauthorized topic ");
}

ParsingError::ErrorInfo ParsingError::sensorTopicMismatch(std::string_view sensor){
    return ErrorInfo(eValue::SensorTopicMismatch, "sensor: " + std::string(sensor) + " writing on unauthorized topic ");
}

ParsingError::ErrorInfo ParsingError::emptyPayload(){
    return ErrorInfo(eValue::EmptyPayload, "Empty Payload: ");
}

ParsingError::ErrorInfo ParsingError::missingMessageHeaderField(std::string_view value){
    return ErrorInfo(eValue::MissingMessageHeaderField, "Missing " + std::string(value) + " from header");
}

ParsingError::ErrorInfo ParsingError::invalidTopic(std::string_view topic){
    return ParsingError::ErrorInfo(ParsingError::eValue::InvalidTopic, "Illegal topic received: " + std::string(topic));
}

ParsingError::ErrorInfo ParsingError::invalidStatus(std::string_view status){
    return ParsingError::ErrorInfo(ParsingError::eValue::InvalidStatus, "Illegal status reveived: " + std::string(status));
}

std::string ParsingError::toString(eValue code){
    switch(code){
        case eValue::InvalidJson: return "InvalidJson";
        case eValue::MissingField: return "MissingField";
        case eValue::InvalidType: return "InvalidType";
        case eValue::UnitMismatch: return "UnitMismatch";
        case eValue::UnknownSensor: return "UnknownSensor";
        case eValue::InvalidTimeStamp: return "InvalidTimeStamp";
        case eValue::DeviceTopicMismatch: return "DeviceTopicMismatch";
        case eValue::SensorTopicMismatch: return "SensorTopicMismatch";
        case eValue::EmptyPayload: return "EmptyPayload";
        case eValue::MissingMessageHeaderField: return "MissingMessageHeaderField";
        case eValue::InvalidTopic: return "InvalidTopic";
    }
    return "UnknownParsingError";
}

inline std::string ParsingError::makeTrace(std::string_view context, std::string_view fn_name){
    std::string out;
    out.reserve(context.size() + 5 + fn_name.size());
    out.append(context);
    out.append(" in ");
    out.append(fn_name);
    out.append(" ");
    return out;
}