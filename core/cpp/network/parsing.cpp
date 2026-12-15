#include"parsing.hpp"


template <std::uint8_t N>
constexpr std::optional<std::array<std::string_view, N>> parsing::splitTopic(const std::string& topic){
    
    std::array<std::string_view, N> tokens{};
    std::uint8_t start = 0;

    for(std::uint8_t i = 0; i < N-1; i++){
        std::uint8_t pos = topic.find('/', start);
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



/**
 * @attention Assumes control over topic domain
 * 
 * @warning Breaks potential char comunication, in that case use std::string
 */

template <typename T>
std::expected<Payload<T>, ParsingError::ErrorInfo> parsing::telemetry::parse(const std::string& topic, const std::string& raw, const std::string& trace){
    ///Lambda to avoid string concatenation when data is valid
    auto full_trace = [&trace]() { return trace + " in parsing::telemetry::parse";};
    const json source = json::parse(raw, nullptr, false);
    Payload<T> result;
    
    /*
    ///Checks topic validity
    if(!topic.starts_with(TOPIC_DOMAIN))
    */

    ///Checks if payload is empty
    if(raw.empty())
        return std::unexpected(ParsingError::emptyPayload().at(full_trace(topic)).origin(topic));


    ///Checks if json of the package as a whole is broken
    if(source.is_discarded() || !source.is_object())
        return std::unexpected(ParsingError::invalidJson(raw.substr(0, ParsingError::MAX_JSON_PRINT_DBG)).at(full_trace(topic)).origin(topic));

   
    ///Checks if FIELD_DEVICE_ID is present, if types match and if topic matchs
    auto it = source.find(FIELD_DEVICE_ID);
    if(it == source.end())
        return std::unexpected(ParsingError::missingField(FIELD_DEVICE_ID).at(full_trace(topic)).origin(topic));
    if(!it->is_string())
        return std::unexpected(ParsingError::invalidType(FIELD_DEVICE_ID, "string", it->type_name()).at(full_trace(topic)).origin(topic));
    
    auto tokens_wrapper = splitTopic(topic);


    ///Checks if topic is legal
    if(!topic_wrapper.has_value())
        return std::unexpected(ParsingError::invalidTopic(topic).at(full_trace(topic)).origin(topic).msg("Invalid number of arguments"));
    
    auto tokens = tokens_wrapper.value();
    if(tokens.size() != TOPIC_COMPONENTS || tokens.at(DOMAIN_TOPIC_INDEX) != TOPIC_DOMAIN || tokens.at(CHANNEL_TOPIC_INDEX) != DATA_SUBDOMAIN)
        return std::unexpected(ParsingError::invalidTopic(topic).at(full_trace(topic)).origin(topic).msg("Invalid value of names for topic segments"));
    ///Checks if device is legal
    //FIX SHOULD CHECK IF DEVICE EXISTS
    if(tokens.at(DEVICE_TOPIC_INDEX) != get_ref<const std::string&>())
        return std::unexpected(ParsingError::deviceTopicMismatch(tokens.at(DEVICE_TOPIC_INDEX)).at(full_trace(topic)).origin(topic));
    result.device_id = tokens.at(DEVICE_TOPIC_INDEX);
    
    ///Repeats checks on Sensor
    it = source.find(FIELD_SENSOR_ID);
    if(it == source.end())
        return std::unexpected(ParsingError::missingField(FIELD_SENSOR_ID).at(full_trace(topic)).origin(topic));
    if(!it->is_string())
        return std::unexpected(ParsingError::invalidType(FIELD_SENSOR_ID, "string", it->type_name()).at(full_trace(topic)).origin(topic));
    
    /* FIX SHOULD CHECK IF SENSOR EXISTS
    if(tokens.at(3) != get_ref<const std::string&>())
        return std::unexpected(ParsingError::sensorTopicMismatch(tokens[3]).at(full_trace(topic)).origin(topic));
    */

    result.sensor_id = it->get<std::string>();

    ///Checks if message id is present and if it is unsiged int
    it = source.find(FIELD_MESSAGE_ID);
    if(it == source.end())
        return std::unexpected(ParsingError::missingField(FIELD_MESSAGE_ID).at(full_trace(topic)).origin(topic));
    if(!it->is_number_integer() || !it->is_number_unsigned())
        return std::unexpected(ParsingError::invalidType(FIELD_MESSAGE_ID, "unsigned long", it->type_name()).at(full_trace(topic)).origin(topic));

    result.message_id = it->get<std::uint64_t>();

    ///Checks if time stamp is present
    it = source.find(FIELD_SENT_TIMESTAMP);
    if(it == source.end())
        return std::unexpected(ParsingError::missingField(FIELD_SENT_TIMESTAMP).at(full_trace(topic)).origin(topic));

    if(!it->is_string())
        return std::unexpected(ParsingError::invalidTimeStamp(it->dump()).at(full_trace(topic)).origin(topic).msg("Expected string in json but got " + std::string(it->type_name())));

    ///Builds it back from string and checks if format is valid
    std::istringstream iss{it->get<std::string>()};
    std::chrono::system_clock::time_point sent_time;

    iss >> std::chrono::parse("%FT%T%Z", sent_time);
    if(iss.fail() || iss.peek() != std::istringstream::traits_type::eof())
        return std::unexpected(ParsingError::invalidTimeStamp(get_ref<const std::string&>()).at(full_trace(topic)).origin(topic).msg("Invalid format in timestamp"));

    ///Checks wether timestamp is valid
    if(sent_time <= std::chrono::system_clock::now())
        return std::unexpected(ParsingError::invalidTimeStamp(get_ref<const std::string&>()).at(full_trace(topic)).origin(topic).msg("Illegal time stamp, sent before arrival"));

    result.timestamp = std::move(sent_time);

    ///Checks for the existance of value and for type validity
    it = source.find(FIELD_VALUE);
    if(it == source.end())
        return std::unexpected(ParsingError::missingField(FIELD_VALUE).at(full_trace(topic)).origin(topic));

    T data;
    ///Optimization for double
    if constexpr (std::is_same_v<T, double>){
        if(!it->is_number())
            return std::unexpected(ParsingError::invalidType(FIELD_VALUE, "double", it->type_name()).at(full_trace(topic)).origin(topic).msg("[DBG]: Fast way"));
        else
            data = it->get<double>();
    }else{
        ///Checks for type compliance with a set of possible types
        if constexpr (std::is_same_v<T, bool>){
            if(!it->is_boolean())
                return std::unexpected(ParsingError::invalidType(FIELD_VALUE, "bool", it->type_name()).at(full_trace(topic)).origin(topic));
        }else if constexpr(std::is_arithmetic_v<T>){
            if(!it->is_number())
                return std::unexpected(ParsingError::invalidType(FIELD_VALUE, typeid(T).name(), it->type_name()).at(full_trace(topic)).origin(topic));
        }else if constexpr(std::is_same_v<T, std::string>){
            if(!it->is_string())
                return std::unexpected(ParsingError::invalidType(FIELD_VALUE, "string", it->type_name()).at(full_trace(topic)).origin(topic));
        }else{
            if(!it->is_object())
                return std::unexpected(ParsingError::invalidType(FIELD_VALUE, "strucutred data: " + typeid(T).name(), it->type_name()).at(full_trace(topic)).origin(topic));
        }

        ///Extraction in try catch to consider structured data
        
        try{
            data = it->get<T>();
        }catch(const json::type_error& e){
            return std::unexpected(ParsingError::invalidType(FIELD_VALUE, typeid(T).name(), it->type_name()).at(full_trace(topic)).origin(topic).msg("Type validified but extraction error: " + std::string(e.what())));
        }
    }
    result.raw_value = std::move(data);

    ///Checks existance and type validity of unit
    it = source.find(FIELD_UNIT_OF_MEASUREMENT);
    if(it == source.end())
        return std::unexpected(ParsingError::missingField(FIELD_UNIT_OF_MEASUREMENT).at(full_trace(topic)).origin(topic));
    if(!it->is_string())
        return std::unexpected(ParsingError::invalidType(FIELD_UNIT_OF_MEASUREMENT, "string", it->type_name()).at(full_trace(topic)).origin(topic));

    //COULD IMPLEMENT: CHECK IF UNIT IS VALID FOR MESAUREMENT
    auto registry_check = UnitOfMeasaurementRegistry::getId(it->get<std::string>());
    if(!registry_check.has_value())
        return std::unexpected(ParsingError::unitMismatch(get_ref<const std::string&>(), "FIX ME").at(full_trace(topic)).origin(topic).msg("[TO DEV]:FIX THE EXPECTED"));
    
    result.unit = registry_check.value();
    return result;
}

template std::expected<Payload<double>, ParsingError::ErrorInfo> parsing::telemetry::parse<double>(const std::string& topic, const std::string& raw, const std::string& trace);