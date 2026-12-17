#include"parsing.hpp"


template <std::uint8_t N>
constexpr std::optional<std::array<std::string_view, N>> parsing::splitTopic(std::string_view topic){
    
    std::array<std::string_view, N> tokens{};
    std::size_t start = 0;

    for(std::uint8_t i = 0; i < N-1; i++){
        std::size_t pos = topic.find('/', start);
        ///Invalid if less than N segments
        if(pos == std::string_view::npos)
            return std::nullopt;

        tokens[i] = topic.substr(start, pos-start);
        start = pos + 1;
    }

    ///Invalid if more than N segments
    if(topic.find('/', start) != std::string_view::npos)
        return std::nullopt;
    tokens[N-1] = topic.substr(start);

    return tokens;
}

std::optional<std::unexpected<ParsingError::ErrorInfo>> parsing::splitAndValidateTopic(const std::string& topic, std::array<std::string_view, DATA_TOPIC_COMPONENTS>& tokens, bool& is_data, const std::string& trace){
    if(!topic.starts_with(TOPIC_DOMAIN))
        return std::unexpected(ParsingError::invalidTopic(topic).at(ParsingError::makeTrace(trace, "parsing::splitAndValidateTopic")).origin(topic).msg("Wrong domain"));
    tokens[DOMAIN_TOPIC_INDEX] = TOPIC_DOMAIN;
    std::size_t start = topic.find('/', 0);
    if(start++ == std::string_view::npos)
        return std::unexpected(ParsingError::invalidTopic(topic).at(ParsingError::makeTrace(trace, "parsing::splitAndValidateTopic")).origin(topic).msg("DeviceId absent"));
    std::size_t pos = topic.find('/', start);
    tokens[DEVICE_TOPIC_INDEX] = topic.substr(start, pos-start);
    if(pos == std::string_view::npos)
        return std::unexpected(ParsingError::invalidTopic(topic).at(ParsingError::makeTrace(trace, "parsing::splitAndValidateTopic")).origin(topic).msg("ChannelType absent"));
    start = pos+1;
    pos = topic.find('/', start);
    tokens[CHANNEL_TOPIC_INDEX] = topic.substr(start, pos-start);
    if(pos != std::string_view::npos){
        if(tokens[CHANNEL_TOPIC_INDEX] != DATA_SUBDOMAIN)
            return std::unexpected(ParsingError::invalidTopic(topic).at(ParsingError::makeTrace(trace, "parsing::splitAndValidateTopic")).origin(topic).msg("Illegal data channel"));
        is_data = true;
        start = pos+1;
        pos = topic.find('/', start);
        if(pos != std::string_view::npos)
            return std::unexpected(ParsingError::invalidTopic(topic).at(ParsingError::makeTrace(trace, "parsing::splitAndValidateTopic")).origin(topic).msg("Topic Domain too long"));
        tokens[MEASUREMENT_TOPIC_INDEX] = topic.substr(start, pos-start);
    }else if(tokens[CHANNEL_TOPIC_INDEX] != STATUS_SUBDOMAIN)
        return std::unexpected(ParsingError::invalidTopic(topic).at(ParsingError::makeTrace(trace, "parsing::splitAndValidateTopic")).origin(topic).msg("Illegal Status Channel"));
    else
        is_data = false; 
    return std::nullopt;      
}



/**
 * @warning Breaks potential char parametrization, if you need to communicate chars use std::string
 * 
 * ASSUMES: raw is not empty
 * ASSUMES: source is a valid JSON
 */

template <typename T>
std::expected<Payload<T>, ParsingError::ErrorInfo> parsing::telemetry::parse(const json& source, const std::string& device_from_topic, const std::string& trace){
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
        return std::unexpected(ParsingError::missingField(FIELD_DEVICE_ID).at(ParsingError::makeTrace(trace, "parsing::telemetry::parse"));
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

template std::expected<Payload<double>, ParsingError::ErrorInfo> parsing::telemetry::parse<double>(const json& source, const std::string& device_from_topic, const std::string& trace);

/// @attention only valid states @see device_status. CASE SENSITIVE
/// ASSUMES: string raw to be not empty
/// ASSUMES: source is valid json
std::expected<DeviceStatus, ParsingError::ErrorInfo> parsing::status::parse(const json& source, const std::string& device_from_topic, const std::string& trace){
    DeviceStatus result;

    ///CHECK RAW EMPTY -> MOVED ABOVE
    ///CHECK JSON VALIDITY -> MOVED ABOVE

    //TO DO: checks if device exists
    auto it = source.find(FIELD_DEVICE_ID);
    if(it == source.end())
        return std::unexpected(ParsingError::missingField(FIELD_DEVICE_ID).at(ParsingError::makeTrace(trace, "parsing::status::parse")));
    if(!it->is_string())
        return std::unexpected(ParsingError::invalidType(FIELD_DEVICE_ID, "string", it->type_name()).at(ParsingError::makeTrace(trace, "parsing::status::parse")));


    ///CHECK TOPIC VALIDITY -> MOVED ABOVE

    if(device_from_topic != it->get_ref<const std::string&>())
        return std::unexpected(ParsingError::deviceTopicMismatch(it->get_ref<const std::string&>()).at(ParsingError::makeTrace(trace, "parsing::stauts::parse")));
    result.device_id = device_from_topic;

    it = source.find(parsing::FIELD_STATUS);
    if(it == source.end())
        return std::unexpected(ParsingError::missingField(FIELD_STATUS).at(ParsingError::makeTrace(trace, "parsing::stauts::parse")));
    if(!it->is_string())
        return std::unexpected(ParsingError::invalidType(FIELD_STATUS, "string", it->type_name()).at(ParsingError::makeTrace(trace, "parsing::stauts::parse")));
    ///Checks for valid state
    const std::string& s = it->get_ref<const std::string&>();
    if(s != toString(device_status::OFFLINE) && s != toString(device_status::ONLINE))
        return std::unexpected(ParsingError::invalidStatus(s).at(ParsingError::makeTrace(trace, "parsing::stauts::parse")));
    result.s = (s == "online") ? device_status::ONLINE : device_status::OFFLINE;

    it = source.find(FIELD_SENT_TIMESTAMP);
    if(it == source.end())
        return std::unexpected(ParsingError::missingField(FIELD_SENT_TIMESTAMP).at(ParsingError::makeTrace(trace, "parsing::stauts::parse")));

    if(!it->is_string())
        return std::unexpected(ParsingError::invalidTimeStamp(it->dump()).at(ParsingError::makeTrace(trace, "parsing::stauts::parse")).msg("Expected string in json but got " + std::string(it->type_name())));

    ///Builds it back from string and checks if format is valid
    std::istringstream iss{it->get<std::string>()};
    std::chrono::system_clock::time_point sent_time;

    iss >> std::chrono::parse(TIME_FORMAT, sent_time);
    if(iss.fail() || iss.peek() != std::istringstream::traits_type::eof())
        return std::unexpected(ParsingError::invalidTimeStamp(it->get_ref<const std::string&>()).at(ParsingError::makeTrace(trace, "parsing::stauts::parse")).msg("Invalid format in timestamp"));

    ///Checks wether timestamp is valid
    if(sent_time >= std::chrono::system_clock::now())
        return std::unexpected(ParsingError::invalidTimeStamp(it->get_ref<const std::string&>()).at(ParsingError::makeTrace(trace, "parsing::stauts::parse")).msg("Illegal time stamp, sent before arrival"));

    result.timestamp = std::move(sent_time);

    return result;
}

template <typename T>
std::expected<DecodedMessage<T>, ParsingError::ErrorInfo> parsing::decode(const std::string& topic, const std::string& raw, const std::string& trace){
    DecodedMessage<T> result;
    std::array<std::string_view, DATA_TOPIC_COMPONENTS> tokens{};    
    bool is_data;
    
    auto tokenization_result = splitAndValidateTopic(topic, tokens, is_data, "parsing::decode");
    if(tokenization_result.has_value())
        return tokenization_result.value();

    if(raw.empty() || raw == EMPTY_JSON_STRING_DUMP)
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
    return parsing_result.error().origin(topic);
}
