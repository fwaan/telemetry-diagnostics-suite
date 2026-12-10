#pragma once
#include<string>

/**
 * @brief static class that encapsulates the enumeration of types of parsing error as well as some functionalities
 * 
 */
class ParsingError{

    /**
     * 
     * @enum
     * 
     * Enumerates types of parsing error that can arise from validating a mqtt Message
     * 
     */
    enum eValue{
        InvalidJson, ///Arises when a Payload json arrives cut or does not follow the order convention
        MissingField, ///Arises when a field is missing from the payload
        InvalidType, ///Arises when a type mismatch occours within an expected value in @see Payload and the actual payload
        UnitMismatch, ///Arises when the unit does not match with the declared unit from the sensor
        UnknownSensor, ///Arises when sensor id is not known
        InvalidTimeStamp, ///Arises when the type or format of the timestamp red from the payload is not recognized
        DeviceTopicMismatch, ///Arises if a sensor is writing on a topic he doesn't own
        EmptyPayload, ///MoreSpecific invalid Json, the payload is empty
    };


    /**
     * 
     * 
     * 
     */
    static std::string toString(eValue err, const std::string& msg);
};
