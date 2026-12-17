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

std::optional<std::unexpected<ParsingError::ErrorInfo>> parsing::splitAndValidateTopic(std::string_view topic, std::array<std::string_view, DATA_TOPIC_COMPONENTS>& tokens, bool& is_data, std::string_view trace){
    if(!topic.starts_with(TOPIC_DOMAIN))
        return std::unexpected(ParsingError::invalidTopic(topic).at(ParsingError::makeTrace(trace, "parsing::splitAndValidateTopic")).origin(topic).msg("Wrong domain"));
    tokens[DOMAIN_TOPIC_INDEX] = TOPIC_DOMAIN;
    std::size_t start = topic.find('/');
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


std::expected<DeviceStatus, ParsingError::ErrorInfo> parsing::status::parse(const json& source, std::string_view device_from_topic, std::string_view trace){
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

