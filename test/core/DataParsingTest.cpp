#include<gtest/gtest.h>
#include<filesystem>
#include<fstream>
#include<stdexcept>
#include<string>
#include<chrono>
#include<sstream>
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
        auto id = UnitOfMeasaurementRegistry::getInstance().getId("°C");
        ASSERT_TRUE(id.has_value());
        EXPECT_EQ(payload.unit, id.value());
    }

public:
    static constexpr const char* one = "01_nominale_minimo.json";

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
    UnitOfMeasaurementRegistry::getInstance().getOrCreateId("°C");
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
    UnitOfMeasaurementRegistry::getInstance().getOrCreateId("°C");
    const nlohmann::json all = load_scenario(one);
    const nlohmann::json messages = extractMessages(all);
    std::uint64_t valid = 0;

    for(const auto& m: messages){
        const std::string topic = parseTopic(m);
        EXPECT_EQ(topic, m[parsing::FIELD_TOPIC].get<std::string>());
        const nlohmann::json pl = extractPayload(m);
        const std::string raw = pl.dump();
        auto payload_wrapper = parsing::telemetry::parse<double>(topic, raw, "In test function: [AllPacketsShouldBeAcceptedAndAllPayloadsShouldCoincide]");
        ASSERT_TRUE(payload_wrapper.has_value());
        valid++;
        Payload<double> payload = payload_wrapper.value();
        EXPECT_EQPL(payload, pl);
    }

    EXPECT_EQ(valid, all["expected"]["accepted"].get<std::uint64_t>());
}