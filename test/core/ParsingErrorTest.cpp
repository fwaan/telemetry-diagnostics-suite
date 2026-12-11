#include<gtest/gtest.h>
#include<gmock/gmock.h>
#include"ParsingError.hpp"

using ::testing::HasSubstr;

TEST(ParsingErrorTest, FactoryErrorCodeCorrectness) {
    EXPECT_EQ(ParsingError::eValue::InvalidJson, 
              ParsingError::invalidJson("{\"broke\": \"bro\"}").error_code);

    EXPECT_EQ(ParsingError::eValue::MissingField, 
              ParsingError::missingField("temperature").error_code);

    EXPECT_EQ(ParsingError::eValue::InvalidType, 
              ParsingError::invalidType("temperature", "float", "string").error_code);

    EXPECT_EQ(ParsingError::eValue::UnitMismatch, 
              ParsingError::unitMismatch("F", "C").error_code);

    EXPECT_EQ(ParsingError::eValue::UnknownSensor, 
              ParsingError::unknownSensor("sensor_99").error_code);

    EXPECT_EQ(ParsingError::eValue::InvalidTimeStamp, 
              ParsingError::invalidTimeStamp("2026-99-99T00:00:00Z").error_code);

    EXPECT_EQ(ParsingError::eValue::DeviceTopicMismatch, 
              ParsingError::deviceTopicMismatch("device_01").error_code);

    EXPECT_EQ(ParsingError::eValue::SensorTopicMismatch, 
              ParsingError::sensorTopicMismatch("sensor_01").error_code);

    EXPECT_EQ(ParsingError::eValue::EmptyPayload, 
              ParsingError::emptyPayload().error_code);
}

TEST(ParsingErrorTest, DebugStringCorrectness){
    auto error = ParsingError::invalidType("value", "double", "string");

    EXPECT_THAT(error.message, HasSubstr("value"));
    EXPECT_THAT(error.message, HasSubstr("double"));
    EXPECT_THAT(error.message, HasSubstr("string"));

}

TEST(ParsingErrorTest, DecoratorCorrectness){
    auto error = ParsingError::emptyPayload()
                                .at("DecoratorCorrectness")
                                .origin("/test/mqtt/")
                                .msg("should work");

    EXPECT_THAT(error.message, HasSubstr("DecoratorCorrectness"));
    EXPECT_THAT(error.message, HasSubstr("/test/mqtt/"));
    EXPECT_THAT(error.message, HasSubstr("should work"));
}

TEST(ParsingErrorTest, toStringIsExpected){
    using eValue = ParsingError::eValue;

    const std::vector<std::pair<eValue, std::string>> testCases = {
        {eValue::InvalidJson,         "InvalidJson"},
        {eValue::MissingField,        "MissingField"},
        {eValue::InvalidType,         "InvalidType"},
        {eValue::UnitMismatch,        "UnitMismatch"},
        {eValue::UnknownSensor,       "UnknownSensor"},
        {eValue::InvalidTimeStamp,    "InvalidTimeStamp"},
        {eValue::DeviceTopicMismatch, "DeviceTopicMismatch"},
        {eValue::SensorTopicMismatch, "SensorTopicMismatch"},
        {eValue::EmptyPayload,        "EmptyPayload"}
    };

    for (const auto& [code, expectedStr] : testCases) {
        std::string result = ParsingError::toString(code);
        EXPECT_FALSE(result.empty());
        EXPECT_EQ(result, expectedStr);
    }

    auto invalidCode = static_cast<eValue>(999);
    std::string fallbackResult = ParsingError::toString(invalidCode);
    EXPECT_FALSE(fallbackResult.empty());
    EXPECT_EQ(fallbackResult, "UnknownParsingError");

}