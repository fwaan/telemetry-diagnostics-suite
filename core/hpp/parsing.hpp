#pragma once
#include<expected>
#include<nlohmann/json.hpp>
#include"Payload.hpp"
#include"ParsingError.hpp"
#include"UnitOfMeasaurementRegistry.hpp"

/**
 * @author giam3tta
 * 
 * @namespace
 * 
 * @brief encapusaltes the methods to extract and validate data from mqtt messages
 * 
 * @details collection of methods to extract and validate data from json @see nlohmann json received from paho @see paho
 * organized in sub namespaces for the type of data to be validated
 * 
 */
namespace parsing{

    using json = nlohmann::json;

    constexpr char* TOPIC_DOMAIN = "aeromonitor";
    constexpr char* DATA_SUMDOMAIN = "telemetry";
    constexpr char*STATUS_SUBDOMAIN = "status";

    constexpr char* FIELD_DEVICE_ID = "device_id";
    constexpr char* FIELD_SENSOR_ID = "sensor_id";
    constexpr char* FIELD_MESSAGE_ID = "message_id";
    constexpr char* FIELD_SENT_TIMESTAMP = "timestamp";
    constexpr char* FIELD_VALUE = "value";
    constexpr char* FIELD_UNIT_OF_MEASUREMENT = "unit";

    /**
     * @namespace
     * 
     * @brief sub-namespace specific for extracting data from Payload
     * 
     * @details contains subroutines relative to the errors of @see ParsingError and @see Payload
     * main method is parse()
     */
    namespace telemetry{

        /**
         * @brief parses the json for a data value
         * 
         * @details checks the validity of the json against the expected standard @see resources/example_payload.json
         * 
         * @param topic the topic on which the message is coming from
         * @param raw the json to be parsed as a string, it is jsonified in the function to avoid delegation of responsibility to the caller
         * @param trace optional trace of the caller for debugging purposes @default = ""
         * 
         * @returns a std::expected with a valid payload if everything was correct, otherwise an error with details on what happened @see ParsingError
         */

         // REMEBER TO FIX REFERENCE TO SENSOR DB TO GET THE EXPECTED UNIT OF MEASUREMENT
         // FIX CHECKS DEVICE EXISTS
         // FIX CHECKS SENSOR EXISTS
        template <typename T>
        std::expected<Payload<T>, ParsingError::ErrorInfo> parse(const std::string& topic, const std::string& raw, const std::string& trace = "");


        /**
         * @brief Compiler optimization for parse templated to double
         * @see parse
         */
        extern template std::expected<Payload<double>, ParsingError::ErrorInfo> parse<double>(const std::string& topic, const std::string& raw, const std::string& trace);
    }

}