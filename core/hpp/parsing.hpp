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
    constexpr std::string_view EMPTY_JSON = "{}";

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
    std::optional<std::unexpected<ParsingError::ErrorInfo>> splitAndValidateTopic(std::string_view topic, std::array<std::string_view, DATA_TOPIC_COMPONENTS>& tokens, bool& is_data, std::string_view trace = "");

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
         * @warning Breaks potential char parametrization, if you need to communicate chars use std::string
         * 
         * ASSUMES: raw is not empty
         * ASSUMES: source is a valid JSON
         * 
         * @returns a std::expected with a valid payload if everything was correct, otherwise an error with details on what happened @see ParsingError
        */

         // FIX CHECKS DEVICE EXISTS
         // FIX CHECKS SENSOR EXISTS
        template <typename T>
        std::expected<Payload<T>, ParsingError::ErrorInfo> parse(const json& source, std::string_view device_from_topic, std::string_view trace = ""){
            ///Lambda to avoid string concatenation when data is valid
            Payload<T> result;
            
            /*
            ///Checks topic validity
            if(!topic.starts_with(TOPIC_DOMAIN))
            */

            ///Checks if payload is empty -> MOVED ABOVE

            ///Checks if json of the package as a whole is broken -> MOVED ABOVE
            
            ///Checks if FIELD_DEVICE_ID is present, if types match and if topic matchs
            auto it = source.find(FIELD_DEVICE_ID);
            if(it == source.end())
                return std::unexpected(ParsingError::missingField(FIELD_DEVICE_ID).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
            if(!it->is_string())
                return std::unexpected(ParsingError::invalidType(FIELD_DEVICE_ID, "string", it->type_name()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
            
            ///Checks if topic is legal -> MOVED ABOVE

            ///Checks if device is legal
            //FIX SHOULD CHECK IF DEVICE EXISTS
            if(device_from_topic != it->get_ref<const std::string&>())
                return std::unexpected(ParsingError::deviceTopicMismatch(it->get_ref<const std::string&>()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
            result.device_id = device_from_topic;
            
            ///Repeats checks on Sensor
            it = source.find(FIELD_SENSOR_ID);
            if(it == source.end())
                return std::unexpected(ParsingError::missingField(FIELD_SENSOR_ID).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
            if(!it->is_string())
                return std::unexpected(ParsingError::invalidType(FIELD_SENSOR_ID, "string", it->type_name()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
            
            /* FIX SHOULD CHECK IF SENSOR EXISTS
            if(tokens.at(3) != get_ref<const std::string&>())
                return std::unexpected(ParsingError::sensorTopicMismatch(tokens[3]).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
            */
            result.sensor_id = it->get<std::string>();

            ///Checks if message id is present and if it is unsiged int
            it = source.find(FIELD_MESSAGE_ID);
            if(it == source.end())
                return std::unexpected(ParsingError::missingField(FIELD_MESSAGE_ID).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
            if(!it->is_number_integer() || !it->is_number_unsigned())
                return std::unexpected(ParsingError::invalidType(FIELD_MESSAGE_ID, "unsigned long", it->type_name()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));

            result.message_id = it->get<std::uint64_t>();

            ///Checks if time stamp is present
            it = source.find(FIELD_SENT_TIMESTAMP);
            if(it == source.end())
                return std::unexpected(ParsingError::missingField(FIELD_SENT_TIMESTAMP).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));

            if(!it->is_string())
                return std::unexpected(ParsingError::invalidTimeStamp(it->dump()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")).msg("Expected string in json but got " + std::string(it->type_name())));

            ///Builds it back from string and checks if format is valid
            std::istringstream iss{it->get<std::string>()};
            std::chrono::system_clock::time_point sent_time;

            iss >> std::chrono::parse(TIME_FORMAT, sent_time);
            if(iss.fail() || iss.peek() != std::istringstream::traits_type::eof())
                return std::unexpected(ParsingError::invalidTimeStamp(it->get_ref<const std::string&>()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")).msg("Invalid format in timestamp"));

            ///Checks wether timestamp is valid
            if(sent_time >= std::chrono::system_clock::now())
                return std::unexpected(ParsingError::invalidTimeStamp(it->get_ref<const std::string&>()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")).msg("Illegal time stamp, sent before arrival"));

            result.timestamp = std::move(sent_time);

            ///Checks for the existance of value and for type validity
            it = source.find(FIELD_VALUE);
            if(it == source.end())
                return std::unexpected(ParsingError::missingField(FIELD_VALUE).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));

            T data;
            ///Optimization for double
            if constexpr (std::is_same_v<T, double>){
                if(!it->is_number())
                    return std::unexpected(ParsingError::invalidType(FIELD_VALUE, "double", it->type_name()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
                else
                    data = it->get<double>();
            }else{
                ///Checks for type compliance with a set of possible types
                if constexpr (std::is_same_v<T, bool>){
                    if(!it->is_boolean())
                        return std::unexpected(ParsingError::invalidType(FIELD_VALUE, "bool", it->type_name()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
                }else if constexpr(std::is_arithmetic_v<T>){
                    if(!it->is_number())
                        return std::unexpected(ParsingError::invalidType(FIELD_VALUE, typeid(T).name(), it->type_name()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
                }else if constexpr(std::is_same_v<T, std::string>){
                    if(!it->is_string())
                        return std::unexpected(ParsingError::invalidType(FIELD_VALUE, "string", it->type_name()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
                }else{
                    if(!it->is_object())
                        return std::unexpected(ParsingError::invalidType(FIELD_VALUE, "strucutred data: " + std::string(typeid(T).name()), it->type_name()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
                }

                ///Extraction in try catch to consider structured data
                
                try{
                    data = it->get<T>();
                }catch(const json::type_error& e){
                    return std::unexpected(ParsingError::invalidType(FIELD_VALUE, typeid(T).name(), it->type_name()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")).msg("Type validified but extraction error: " + std::string(e.what())));
                }
            }
            result.raw_value = std::move(data);

            ///Checks existance and type validity of unit
            it = source.find(FIELD_UNIT_OF_MEASUREMENT);
            if(it == source.end())
                return std::unexpected(ParsingError::missingField(FIELD_UNIT_OF_MEASUREMENT).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
            if(!it->is_string())
                return std::unexpected(ParsingError::invalidType(FIELD_UNIT_OF_MEASUREMENT, "string", it->type_name()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));

            //COULD IMPLEMENT: CHECK IF UNIT IS VALID FOR MEASUREMENT
            auto registry_check = UnitOfMeasurementRegistry::getInstance().getId(it->get<std::string>());
            if(!registry_check.has_value())
                return std::unexpected(ParsingError::unknownUnit(it->get_ref<const std::string&>()).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")));
            
            result.unit = registry_check.value();
            return result;
        }

        /**
         * @brief Compiler optimization for parse templated to double
         * @see parse
         */
        template std::expected<Payload<double>, ParsingError::ErrorInfo> parse<double>(const json& source, std::string_view device_from_topic, std::string_view trace);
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
         * @attention only valid states @see device_status. CASE SENSITIVE
         * ASSUMES: string raw to be not empty
         * ASSUMES: source is valid json
         * 
         * @returns a std::expected with valid DeviceStatus if everything , otherwise an error with details on what happened @see ParsingError
         */

         //TO UNDERSTAND: Does the status of the device have to reflect the status of its sensors?
        std::expected<DeviceStatus, ParsingError::ErrorInfo> parse(const json& source, std::string_view device_from_topic, std::string_view trace = "");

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
    std::expected<DecodedMessage<T>, ParsingError::ErrorInfo> decode(std::string_view topic, std::string_view raw, std::string_view trace = ""){
        DecodedMessage<T> result;
        std::array<std::string_view, DATA_TOPIC_COMPONENTS> tokens{};    
        bool is_data;
        
        auto tokenization_result = splitAndValidateTopic(topic, tokens, is_data, "parsing::decode");
        if(tokenization_result.has_value())
            return tokenization_result.value();

        if(raw.empty() || raw == EMPTY_JSON_STRING_DUMP || raw == EMPTY_JSON)
            return std::unexpected(ParsingError::emptyPayload().at(ParsingError::makeTrace(trace, "parsing::decode")).origin(topic));

        const json source = json::parse(raw, nullptr, false);
        if(source.is_discarded() || !source.is_object())
            return std::unexpected(ParsingError::invalidJson(raw.substr(0, ParsingError::MAX_JSON_PRINT_DBG)).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse")).origin(topic));

        std::expected<DecodedMessage<T>, ParsingError::ErrorInfo> parsing_result;
        if(is_data)
            parsing_result = telemetry::parse<T>(source, tokens[DEVICE_TOPIC_INDEX], "parsing::decode");
        else
            parsing_result = status::parse(source, tokens[DEVICE_TOPIC_INDEX], "parsing::decode");

        if(parsing_result.has_value())
            return parsing_result.value();
        parsing_result.error().origin(topic);
        return parsing_result;
    }

    /**
    * @brief Compiler optimization for parse templated to double
    * @see parse
    */
   std::expected<DecodedMessage<double>, ParsingError::ErrorInfo> decode(std::string_view topic, std::string_view raw, std::string_view trace);

}