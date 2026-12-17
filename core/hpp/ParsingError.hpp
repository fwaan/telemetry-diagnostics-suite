#pragma once
#include<string>
#include<cstdint>

/**
 * @author giam3tta
 * 
 * @namespace
 * @brief encapsulates errors structures and functions
 * 
 * @details to be considered as a static factory of error Info, for each message a method is defined
 * that aids the most detailed description of the error.
 * 
 * 
 */
namespace ParsingError{


    /**
     * 
     * @enum
     * 
     * Enumerates types of parsing error that can arise from validating a mqtt Message
     * 
     */
    enum class eValue{
        InvalidJson, ///Arises when a Payload json arrives cut or does not follow the order convention
        MissingField, ///Arises when a field is missing from the payload
        InvalidType, ///Arises when a type mismatch occours within an expected value in @see Payload and the actual payload
        UnitMismatch, ///Arises when the unit does not match with the declared unit from the sensor
        UnknownUnit, ///Arises when the unit is not found
        UnknownSensor, ///Arises when sensor id is not known
        InvalidTimeStamp, ///Arises when the type or format of the timestamp red from the payload is not recognized
        DeviceTopicMismatch, ///Arises if a device is writing on a topic he doesn't own
        SensorTopicMismatch, ///Arises if a sensor is writing on a topic he doesn't own
        EmptyPayload, ///MoreSpecific invalid Json, the payload is empty
        MissingMessageHeaderField, ///Like Missing Field but for fields in the message encapsulator
        InvalidTopic, ///The topic domain or structure is invalid
        InvalidStatus, ///Invalid value of status for deviceStatus packages
    };

    constexpr std::uint8_t MAX_JSON_PRINT_DBG = 150;

    /**
     * 
     * @struct
     * 
     * @brief incapsulates error code with formatted message so that the code can be transported indipendently
     * 
     * @details uses fluent decorator design pattern to insert optional fields common to every error type thus
     * making the specific factory methods for each type more specific and less repetitive
     */
    struct ErrorInfo{
        eValue error_code; ///Code of the error, @see eValue
        std::string message; ///Debugging message 

        ErrorInfo(ParsingError::eValue error_code, std::string message): error_code(error_code), message(message) {}

        /**
         * @brief fluent decorator to trace where the error occoured
         * 
         * @param context where the error occoured
         * 
         * @returns rvalue of the error to be built 
         */
        ErrorInfo&& at(std::string_view context);

        /**
         * @brief fluent decorator to trace on which topic the error occoured
         * 
         * @param topic topic on which the error occoured
         * 
         * @returns rvalue of the error to be built 
         */
        ErrorInfo&& origin(std::string_view topic);

        /**
         * @brief fluent decorator to add optional debugging message
         * 
         * @param message the message to be appended
         * 
         * @returns rvalue of the error to be built 
         */
        ErrorInfo&& msg(std::string_view message);
    };

    /**
     * @brief factory method for InvalidJson error
     * 
     * @param malformed_json carries the arrived json for debugging purposes
     * 
     * @returns ErrorInfo with code InvalidJson
     */
    ErrorInfo invalidJson(std::string_view malformed_json);
    
    /**
     * @brief factory method for MissingField error
     * 
     * @param value traces which value was missing from the payload
     * 
     * @returns ErrorInfo with code MissingField
     */
    ErrorInfo missingField(std::string_view value);

    /**
     * @brief factory method for InvalidType error
     * 
     * @param value traces where in the payload the error occoured
     * @param expected the expected data type
     * @param actual the actual data type
     * 
     * @returns ErrorInfo with code InvalidType
     */
    ErrorInfo invalidType(std::string_view value, std::string_view expected, std::string_view actual);

    /**
     * @brief factory method for UnitMismatch error
     * 
     * @param expected the expected unit of measurement
     * @param actual the actual unit of measurement
     * 
     * @returns ErrorInfo with code UnitMismatch
     */
    ErrorInfo unitMismatch(std::string_view actual, std::string_view expected);

    /**
     * @brief factory method for UnknownUnit error
     * 
     * @param unit name of the unrecognized unit
     * 
     * @returns ErrorInfo with code UnknownUnit
     */
    ErrorInfo unknownUnit(std::string_view unit);

    /**
     * @brief factory method for UnknownSensor error
     * 
     * @param sensor name of the unrecognized sensor
     * 
     * @returns ErrorInfo with code UnknownSensor
     */
    ErrorInfo unknownSensor(std::string_view sensor);

    /**
     * @brief factory method for InvalidTimeStamp error
     * 
     * @param time the invalid timestamp as a string
     * 
     * @returns ErrorInfo with code InvalidTimeStamp
     */
    ErrorInfo invalidTimeStamp(std::string_view time);

    /**
     * @brief factory method for DeviceTopicMismatch error
     * 
     * @related ErrorInfo::origin() required
     * 
     * @param device name of the mismatching device
     * 
     * @returns ErrorInfo with code DeviceTopicMismatch
     */
    ErrorInfo deviceTopicMismatch(std::string_view device);

    /**
     * @brief factory method for SensorTopicMismatch error
     * 
     * @related ErrorInfo::origin() required
     * 
     * @param sensor name of the mismatching sensor
     * 
     * @returns ErrorInfo with code SensorTopicMismatch
     */
    ErrorInfo sensorTopicMismatch(std::string_view sensor);

    /**
     * @brief factory method for EmptyPayload error
     * 
     * @returns ErrorInfo with code EmptyPayload
     */
    ErrorInfo emptyPayload();

    /**
     * @brief factory method for MissingMessageHeaderField error
     * 
     * @param value traces which value was missing from the message encapsulator
     * 
     * @returns ErrorInfo with code MissingMessageHeaderField
     */
    ErrorInfo missingMessageHeaderField(std::string_view value);

    /**
     * @brief factory method for InvalidTopic error
     * 
     * @param topic the illegal topic
     * 
     * @returns ErrorInfo with code InvalidTopic
     */
    ErrorInfo invalidTopic(std::string_view topic);

    /**
     * @brief factory method for InvalidStatus error
     * 
     * @param status the illegal status
     * 
     * @returns ErrorInfo with code InvalidStatus
     */
    ErrorInfo invalidStatus(std::string_view status);

    /**
     * @brief turns eValue enum to corrispective string
     * 
     * @param code error code to be converted
     * 
     * @returns string representation for eValue type
     */
    std::string toString(eValue code);

    /**
     * @brief builds trace fast and on demand to maximize resources
     * 
     * @details thoudth to be used with @see ErrorInfo::at()
     * 
     * @param context the previous context
     * @param fn_name the calling function
     * 
     * @returns std::string of the full trace
     */
    inline std::string makeTrace(std::string_view context, std::string_view fn_name);

};
