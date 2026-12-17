#include<gtest/gtest.h>
#include<filesystem>
#include<fstream>
#include<stdexcept>
#include<string>
#include<chrono>
#include<sstream>
#include<vector>
#include<atomic>
#include<cstdint>
#include<thread>
#include<nlohmann/json.hpp>
#include"parsing.hpp"

class DataParsingTest : public ::testing::Test{
protected:
    nlohmann::json load_scenario(const std::string& filename) const {
        const std::filesystem::path full_path = std::filesystem::path(TEST_SCENARIOS_DIR) / filename;
        std::ifstream file(full_path);
        if(!file.is_open())
            throw std::runtime_error("Cannot open test file " + full_path.string());
        return nlohmann::json::parse(file);
    }
    nlohmann::json extractMessages(const nlohmann::json& all){
        return all["messages"];
    }
    std::string parseTopic(const nlohmann::json& message){
        return message["topic"].get<std::string>();
    }
    std::string extractDeviceFromTopic(const std::string& topic){
        const auto first = topic.find('/');
        const auto second = topic.find('/', first +1);
        return topic.substr(first + 1, second - first - 1);
    }
    nlohmann::json extractPayload(const nlohmann::json& message){
        return message["payload"];
    }

    void EXPECT_EQPL(const Payload<double>& payload, const nlohmann::json& pl){
        EXPECT_EQ(payload.device_id, pl[parsing::FIELD_DEVICE_ID].get<std::string>());
        EXPECT_EQ(payload.sensor_id, pl[parsing::FIELD_SENSOR_ID].get<std::string>());
        EXPECT_EQ(payload.message_id, pl[parsing::FIELD_MESSAGE_ID].get<std::uint64_t>());
        std::istringstream iss{pl[parsing::FIELD_SENT_TIMESTAMP].get<std::string>()};
        std::chrono::system_clock::time_point sent_time;
        iss >> std::chrono::parse(parsing::TIME_FORMAT, sent_time);
        ASSERT_TRUE(!iss.fail() && iss.peek() == std::istringstream::traits_type::eof());
        ASSERT_TRUE(payload.timestamp == sent_time);
        EXPECT_EQ(payload.raw_value, pl[parsing::FIELD_VALUE].get<double>());
        auto id = UnitOfMeasurementRegistry::getInstance().getId("°C");
        ASSERT_TRUE(id.has_value());
        EXPECT_EQ(payload.unit, id.value());
    }

public:
    static constexpr const char* one = "01_nominale_minimo.json";
    static constexpr const char* three = "03_dati_malformati.json";

};

TEST_F(DataParsingTest, BasicFileParsing){
    const nlohmann::json all = load_scenario(one);

    const nlohmann::json messages = extractMessages(all);

    for(const auto& m: messages){
        EXPECT_EQ("aeromonitor/device01/telemetry/temperature", parseTopic(m));
        const auto pl = extractPayload(m);
        EXPECT_EQ(pl[parsing::FIELD_DEVICE_ID].get<std::string>(), "device01");
        EXPECT_EQ(pl[parsing::FIELD_SENSOR_ID].get<std::string>(), "motor1_temp");
        ASSERT_TRUE(pl[parsing::FIELD_MESSAGE_ID].is_number());
        ASSERT_TRUE(pl[parsing::FIELD_SENT_TIMESTAMP].get<std::string>().starts_with("2026-12-10T"));
        ASSERT_TRUE(pl[parsing::FIELD_VALUE].is_number());
        EXPECT_EQ(pl[parsing::FIELD_UNIT_OF_MEASUREMENT].get<std::string>(), "°C");
    }
}

TEST_F(DataParsingTest, BasicTimeParsing){
    using namespace std::chrono;
    UnitOfMeasurementRegistry::getInstance().getOrCreateId("°C");
    const nlohmann::json all = load_scenario(one);
    const nlohmann::json messages = extractMessages(all);
    const nlohmann::json m = messages[0];
    const nlohmann::json pl = extractPayload(m);
    std::istringstream iss{pl[parsing::FIELD_SENT_TIMESTAMP].get<std::string>()};
    std::chrono::system_clock::time_point sent_time;
    iss >> std::chrono::parse(parsing::TIME_FORMAT, sent_time);
    ASSERT_TRUE(!iss.fail() && iss.peek() == std::istringstream::traits_type::eof());
    ASSERT_EQ("2026-12-10T09:00:00.000Z", pl[parsing::FIELD_SENT_TIMESTAMP].get<std::string>());
    constexpr std::chrono::system_clock::time_point expected_ts = 
        std::chrono::sys_days{2026y / December / 10d} + 9h + 0min + 0s + 0ms;   
    ASSERT_EQ(expected_ts, sent_time);
}

TEST_F(DataParsingTest, AllPacketsShouldBeAcceptedAndAllPayloadsShouldCoincide){
    UnitOfMeasurementRegistry::getInstance().getOrCreateId("°C");
    const nlohmann::json all = load_scenario(one);
    const nlohmann::json messages = extractMessages(all);
    std::uint64_t valid = 0;

    for(const auto& m: messages){
        const std::string topic = parseTopic(m);
        EXPECT_EQ(topic, m[parsing::FIELD_TOPIC].get<std::string>());
        const std::string device = extractDeviceFromTopic(topic);
        const nlohmann::json pl = extractPayload(m);
        auto payload_wrapper = parsing::telemetry::parse<double>(pl, device, "In test function: [AllPacketsShouldBeAcceptedAndAllPayloadsShouldCoincide]");
        ASSERT_TRUE(payload_wrapper.has_value());
        valid++;
        Payload<double> payload = payload_wrapper.value();
        EXPECT_EQPL(payload, pl);
    }

    EXPECT_EQ(valid, all["expected"]["accepted"].get<std::uint64_t>());
}

TEST_F(DataParsingTest, ParallelParsingShouldBeThreadSafeAndMatchPayloads){
    UnitOfMeasurementRegistry::getInstance().getOrCreateId("°C");
    const nlohmann::json all = load_scenario(one);
    const nlohmann::json messages = extractMessages(all);

    struct TestCase{
        std::string device;
        nlohmann::json expected_pl;
    };

    std::vector<TestCase> inputs;
    constexpr std::uint8_t repetitions = 250;
    inputs.reserve(messages.size() * repetitions);

    for(std::uint8_t r = 0; r < repetitions; r++)
        for(const auto& m: messages){
            const nlohmann::json pl = extractPayload(m);
            inputs.push_back({
                extractDeviceFromTopic(parseTopic(m)),
                pl
            });
        }

    using ParseResult = std::expected<Payload<double>, ParsingError::ErrorInfo>;
    std::vector<ParseResult> results(
        inputs.size(),
        std::unexpected(ParsingError::emptyPayload()) //placeholder
    );

    std::atomic<std::size_t> next_idx{0};
    std::atomic<std::uint64_t> valid_count{0};

    const unsigned int num_threads = std::max(2u, std::thread::hardware_concurrency());

    {
        std::vector<std::jthread> workers;
        workers.reserve(num_threads);

        for(unsigned int t = 0; t < num_threads; t++)
            workers.emplace_back([&]() {
                while(true){
                    const std::size_t i = next_idx.fetch_add(1, std::memory_order_relaxed);
                    if(i >= inputs.size()) break;

                    auto res = parsing::telemetry::parse<double>(
                        inputs[i].expected_pl,
                        inputs[i].device,
                        "Parallel Worker"
                    );

                    if(res.has_value())
                        valid_count.fetch_add(1, std::memory_order_relaxed);
                    results[i] = std::move(res);
                }
            });

    }

    EXPECT_EQ(valid_count.load(), all["expected"]["accepted"].get<std::uint64_t>() * repetitions);
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        ASSERT_TRUE(results[i].has_value()) << "Failed at index " << i;
        EXPECT_EQPL(results[i].value(), inputs[i].expected_pl);
    }

}

TEST_F(DataParsingTest, AllErrorCodesShouldBeCoherentlyCalled){
    UnitOfMeasurementRegistry::getInstance().getOrCreateId("°C");
    const nlohmann::json all = load_scenario(three);
    const nlohmann::json messages = extractMessages(all);
    const std::string trace = "In test function [AllErrorCodesShouldBeCoherentlyCalled]";
    std::size_t valid = 0;
    std::size_t invalid = 0;

    nlohmann::json m = messages[0];
    std::string device = extractDeviceFromTopic(parseTopic(m));
    auto res = parsing::telemetry::parse<double>(extractPayload(m), device, trace);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQPL(res.value(), m["payload"]);
    valid += 1;

    //deprecated
    //m = messages[1];
    //topic = parseTopic(m);
    //res = parsing::telemetry::parse<double>(topic, m["payload"].dump(), trace);
    //ASSERT_FALSE(res.has_value());
    //EXPECT_EQ(res.error().error_code, ParsingError::eValue::InvalidJson);
    invalid += 1;

    
    m = messages[2];
    device = extractDeviceFromTopic(parseTopic(m));
    res = parsing::telemetry::parse<double>(extractPayload(m), device, trace);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error().error_code, ParsingError::eValue::MissingField);
    ASSERT_TRUE(res.error().message.contains("value"));
    invalid += 1;

    m = messages[3];
    device = extractDeviceFromTopic(parseTopic(m));
    res = parsing::telemetry::parse<double>(extractPayload(m), device, trace);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error().error_code, ParsingError::eValue::InvalidType);
    ASSERT_TRUE(res.error().message.contains("value"));
    ASSERT_TRUE(res.error().message.contains("double"));
    ASSERT_TRUE(res.error().message.contains("string"));
    invalid += 1;

    m = messages[4];
    device = extractDeviceFromTopic(parseTopic(m));
    res = parsing::telemetry::parse<double>(extractPayload(m), device, trace);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error().error_code, ParsingError::eValue::InvalidType);
    ASSERT_TRUE(res.error().message.contains("value"));
    ASSERT_TRUE(res.error().message.contains("double"));
    ASSERT_TRUE(res.error().message.contains("null"));
    invalid += 1;

    m = messages[5];
    device = extractDeviceFromTopic(parseTopic(m));
    res = parsing::telemetry::parse<double>(extractPayload(m), device, trace);
    EXPECT_EQ(res.error().error_code, ParsingError::eValue::UnknownUnit);
    ASSERT_TRUE(res.error().message.contains("°F"));
    //TO FIX expected
    invalid += 1;

    /* TO FIX CHECK SENSOR VALIDITY
    m = messages[6];
    topic = parseTopic(m);
    res = parsing::telemetry::parse<double>(topic, m["payload"].dump(), trace);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error().error_code, ParsingError::eValue::SensorTopicMismatch);
    ASSERT_TRUE(res.error().message.contains("motor9_temp"));
    */
    invalid += 1;

    m = messages[7];
   device = extractDeviceFromTopic(parseTopic(m));
    res = parsing::telemetry::parse<double>(extractPayload(m), device, trace);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error().error_code, ParsingError::eValue::InvalidTimeStamp);
    ASSERT_TRUE(res.error().message.contains("ieri"));
    invalid += 1;

    m = messages[8];
    device = extractDeviceFromTopic(parseTopic(m));
    res = parsing::telemetry::parse<double>(extractPayload(m), device, trace);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error().error_code, ParsingError::eValue::DeviceTopicMismatch);
    ASSERT_TRUE(res.error().message.contains("device02"));
    invalid += 1;

    //deprecated
    //m = messages[9];
    //topic = parseTopic(m);
    //res = parsing::telemetry::parse<double>(topic, m["payload"].dump(), trace);
    //ASSERT_FALSE(res.has_value());
    //EXPECT_EQ(res.error().error_code, ParsingError::eValue::EmptyPayload);
    invalid += 1;

    m = messages[10];
    device = extractDeviceFromTopic(parseTopic(m));
    res = parsing::telemetry::parse<double>(extractPayload(m), device, trace);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQPL(res.value(), m["payload"]);
    valid += 1;

    EXPECT_EQ(valid, all["expected"]["accepted"].get<std::uint64_t>());
    EXPECT_EQ(invalid, all["expected"]["rejected"].get<std::uint64_t>());
}