#include<gtest/gtest.h>
#include<filesystem>
#include<fstream>
#include<stdexcept>
#include<string>
#include<nlohmann/json.hpp>
#include"parsing.hpp"

class DataParsingTest : public ::testing::Test{
protected:
    nlohmann::json load_scenario(const std::string& filename) const {
        const std::filesystem::path full_path = std::filesystem::path("testone/scenarios") / filename;
        std::ifstream file(full_path);
        if(!file.is_open())
            throw std::runtime_error("Cannot open test file" + full_path.string());
        return nlohmann::json::parse(file);
    }
    nlohmann::json extractMessages(const nlohmann::json& all){
        return all["messages"];
    }
    std::string parseTopic(const nlohmann::json& message){
        return message["topic"].get<std::string>();
    }

};

TEST_F(DataParsingTest, BasicFileParsing){
    const nlohmann::json all = load_scenario("01_nominale_minimo.json");

    const nlohmann::json messages = extractMessages(all);

    for(const auto& m: messages){
        EXPECT_EQ("aeromonitor/device01/telemetry/temperature", parseTopic(m));
        EXPECT_EQ(m[parsing::FIELD_DEVICE_ID], "device01");
        EXPECT_EQ(m[parsing::FIELD_SENSOR_ID], "motor1_temp");
        ASSERT_TRUE(m[parsing::FIELD_MESSAGE_ID].is_number());
        ASSERT_TRUE(m[parsing::FIELD_SENT_TIMESTAMP].get<std::string>().starts_with("2026-12-10T"));
        ASSERT_TRUE(m[parsing::FIELD_VALUE].is_number());
        EXPECT_EQ(m[parsing::FIELD_UNIT_OF_MEASUREMENT], "°C");
    }
}