#pragma once
#include<expected>
#include<nlohmann/json.hpp>
#include"Payload.hpp"
#include"ParsingError.hpp"
#include"UnitOfMeasurementRegistry.hpp"
#include"DeviceStatus.hpp"
#include"DecodedMessage.hpp"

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

    constexpr std::string_view TOPIC_DOMAIN = "aeromonitor/";
    constexpr std::string_view DATA_SUBDOMAIN = "telemetry";
    constexpr std::string_view STATUS_SUBDOMAIN = "status";
    constexpr std::uint8_t DATA_TOPIC_COMPONENTS = 4;
    constexpr std::uint8_t STATUS_TOPIC_COMPONENTS = 3;

    constexpr std::uint8_t DOMAIN_TOPIC_INDEX = 0;
    constexpr std::uint8_t CHANNEL_TOPIC_INDEX = 2;
    constexpr std::uint8_t DEVICE_TOPIC_INDEX = 1;
    constexpr std::uint8_t MEASUREMENT_TOPIC_INDEX = 3;

    constexpr std::string TIME_FORMAT = "%FT%T%Z";

    constexpr std::string_view FIELD_DEVICE_ID = "device_id";
    constexpr std::string_view FIELD_SENSOR_ID = "sensor_id";
    constexpr std::string_view FIELD_MESSAGE_ID = "message_id";
    constexpr std::string_view FIELD_SENT_TIMESTAMP = "timestamp";
    constexpr std::string_view FIELD_VALUE = "value";
    constexpr std::string_view FIELD_UNIT_OF_MEASUREMENT = "unit";
    constexpr std::string_view FIELD_TOPIC = "topic";
    constexpr std::string_view FIELD_STATUS = "status";

    constexpr std::string_view EMPTY_JSON_STRING_DUMP = "\"\"";

    /// @brief splits a topic into components as string_view
    /// @details splits a string according to the splitting char '/', assumes topic to be viewable
    /// @param topic the strig to be tokenized
    /// @tparam number of subtopic, differs for status and data domain LEGAL VALUES: DATA_TOPIC_COMPONENTS | STATUS_TOPIC_COMPONENTS
    /// @return optional with array of string views or nullopt if topic is invalid
    /// @deprecated
    /// @see parsing::splitAndValidateTopic
    template <std::uint8_t N>
    constexpr std::optional<std::array<std::string_view, N>> splitTopic(std::string_view topic);

    /** 
     * @brief splits a topic into components whilst checking wether its valid and it follows the convention defined in the consts above
     * @details splits the topic, checks if every field is correct and the lenght of the topic, it also read the channel and puts the flag to true if its data
     *
     * @param topic the topic to be splitted and validated as a string
     * @param tokens the array of tokens of size @see DATA_TOPIC_COMPONENTS
     * @param is_data the flag for data @convention true: data, false: state
     * @param trace the trace for debugging @default = ""
     * 
     * @returns std::optional of std::unexpected -> nothing if no error, unexpected ready to be thrown over if error occoured
     */
    std::optional<std::unexpected<ParsingError::ErrorInfo>> parsing::splitAndValidateTopic(const std::string& topic, std::array<std::string_view, DATA_TOPIC_COMPONENTS>& tokens, bool& is_data, const std::string& trace = "");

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
         * @param source the json to be checked
         * @param device_from_topic name of the device channel for device legality test
         * @param trace optional trace of the caller for debugging purposes @default = ""
         * 
         * @tparam value of the type red by the sensor
         * 
         * @warning call to now() may produce phantom discards: TO TEST
         * 
         * @returns a std::expected with a valid payload if everything was correct, otherwise an error with details on what happened @see ParsingError
        */

         // FIX CHECKS DEVICE EXISTS
         // FIX CHECKS SENSOR EXISTS
        template <typename T>
        std::expected<Payload<T>, ParsingError::ErrorInfo> parse(const json& source, const std::string& device_from_topic, const std::string& trace = "");


        /**
         * @brief Compiler optimization for parse templated to double
         * @see parse
         */
        extern template std::expected<Payload<double>, ParsingError::ErrorInfo> parse<double>(const json& source, const std::string& device_from_topic, const std::string& trace);
    }

    /**
     * @namespace
     * 
     * @brief sub-namespace specific for reading status from messages
     * 
     * @details contains subroutines relative to the @see ParsingError for @see DeviceStatus
     * main method parse
     */
    namespace status{

        /**
         * @brief parse json for a @see DeviceStatus
         * 
         * @details checks the validity of the message against the standard @see resources/example_status.json
         * 
         * built upon and with same cosiderations as @see telemetry::status
         * 
         * @param source the json to be checked
         * @param device_from_topic name of the device channel for device legality test
         * @param trace optional trace of the caller for debugging purposes @default = ""
         * 
         * @returns a std::expected with valid DeviceStatus if everything , otherwise an error with details on what happened @see ParsingError
         */

         //TO UNDERSTAND: Does the status of the device have to reflect the status of its sensors?
        std::expected<DeviceStatus, ParsingError::ErrorInfo> parse(const json& source, const std::string& device_from_topic, const std::string& trace = "");

    }

    /**
     * 
     * BUG: expects proper outside handling of empty json string:
     * I have encountered a "bug" with the way I have implemented this
     * if a json parses an empty string "", if you dump that json it becomes "\"\""
     * making it not idempotent, therefore is important that if the case shall arise
     * especially with mqtt comunication to pass through layers of json conversions (avoid if possible)
     * that the strings shall be properly nullyfied @see nlohmann::json::is_null()
     * 
     * FIX: added explicit control on "\"\""
     * @warning "\"\"" is considered empty string
     */
    template <typename T>
    std::expected<DecodedMessage<T>, ParsingError::ErrorInfo> decode(const std::string& topic, const std::string& raw, const std::string trace = "");

}