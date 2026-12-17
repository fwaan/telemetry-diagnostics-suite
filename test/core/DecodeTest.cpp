#include <gtest/gtest.h>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <variant>
#include <vector>
#include <nlohmann/json.hpp>
#include "parsing.hpp"

class DecodeTest : public ::testing::Test {
protected:
    void SetUp() override {
        UnitOfMeasurementRegistry::getInstance().getOrCreateId("°C");
    }

    nlohmann::json load_scenario(const std::string& filename) const {
        const std::filesystem::path full_path = std::filesystem::path(TEST_SCENARIOS_DIR) / filename;
        std::ifstream file(full_path);
        if (!file.is_open())
            throw std::runtime_error("Cannot open test file " + full_path.string());
        return nlohmann::json::parse(file);
    }

    std::string extractRawPayload(const nlohmann::json& message) const {
        const auto& pl = message["payload"];
        return pl.is_string() ? pl.get<std::string>() : pl.dump();
    }

    static constexpr const char* one = "01D_decode_nominal.json";
    static constexpr const char* two  = "02D_decode_errors.json";
};

TEST_F(DecodeTest, ShouldRouteToCorrectDecodedMessage){
    const nlohmann::json all = load_scenario(one);
    const auto& messages = all["messages"];
    const std::string trace = "In test: [ShouldRouteToCorrectDecodedMessage]";

    std::uint8_t accepted = 0;
    std::uint8_t telemetry_count = 0;
    std::uint8_t status_count = 0;

    for(const auto& m: messages){
        const std::string topic = m["topic"].get<std::string>();
        const std::string raw = extractRawPayload(m);

        auto res = parsing::decode<double>(topic, raw, trace);
        ASSERT_TRUE(res.has_value());
        accepted++;

        if(isPayload(res.value())){
            telemetry_count++;
            const auto& pl = std::get<Payload<double>>(res.value());
            EXPECT_EQ(pl.device_id, m["payload"][parsing::FIELD_DEVICE_ID].get<std::string>());
            EXPECT_EQ(pl.raw_value, m["payload"][parsing::FIELD_VALUE].get<double>());
        }else if(isDeviceStatus(res.value())){
            status_count++;
            const auto& st = std::get<DeviceStatus>(res.value());
            EXPECT_EQ(st.device_id, m["payload"][parsing::FIELD_DEVICE_ID].get<std::string>());
            EXPECT_EQ(toString(st.s), m["payload"][parsing::FIELD_STATUS].get<std::string>());
        }else
            FAIL();
    }

    EXPECT_EQ(accepted, all["expected"]["accepted"].get<std::size_t>());
    EXPECT_EQ(telemetry_count, all["expected"]["telemetry_count"].get<std::size_t>());
    EXPECT_EQ(status_count, all["expected"]["status_count"].get<std::size_t>());
}

TEST_F(DecodeTest, ShouldHandleDecodeErrors) {
    const nlohmann::json all = load_scenario(two);
    const auto& messages = all["messages"];
    const std::string trace = "In test: [ShouldHandleDecodeErrorsAndPropagateOrigin]";

    std::size_t accepted = 0;
    std::size_t rejected = 0;

    {
        const std::string topic = messages[0]["topic"].get<std::string>();
        auto res = parsing::decode<double>(topic, extractRawPayload(messages[0]), trace);
        ASSERT_FALSE(res.has_value());
        rejected++;
    }

    {
        const std::string topic = messages[1]["topic"].get<std::string>();
        auto res = parsing::decode<double>(topic, extractRawPayload(messages[1]), trace);
        ASSERT_FALSE(res.has_value());
        rejected++;
    }

    {
        const std::string topic = messages[2]["topic"].get<std::string>();
        auto res = parsing::decode<double>(topic, extractRawPayload(messages[2]), trace);
        ASSERT_FALSE(res.has_value());
        EXPECT_EQ(res.error().error_code, ParsingError::eValue::EmptyPayload);
        ASSERT_TRUE(res.error().message.contains(topic));
        rejected++;
    }

    {
        const std::string topic = messages[3]["topic"].get<std::string>();
        auto res = parsing::decode<double>(topic, extractRawPayload(messages[3]), trace);
        ASSERT_FALSE(res.has_value());
        EXPECT_EQ(res.error().error_code, ParsingError::eValue::EmptyPayload);
        rejected++;
    }

    {
        const std::string topic = messages[4]["topic"].get<std::string>();
        auto res = parsing::decode<double>(topic, extractRawPayload(messages[4]), trace);
        ASSERT_FALSE(res.has_value());
        EXPECT_EQ(res.error().error_code, ParsingError::eValue::InvalidJson);
        rejected++;
    }

    {
        const std::string topic = messages[5]["topic"].get<std::string>();
        auto res = parsing::decode<double>(topic, extractRawPayload(messages[5]), trace);
        ASSERT_FALSE(res.has_value());
        EXPECT_EQ(res.error().error_code, ParsingError::eValue::InvalidJson);
        rejected++;
    }

    {
        const std::string topic = messages[6]["topic"].get<std::string>();
        auto res = parsing::decode<double>(topic, extractRawPayload(messages[6]), trace);
        ASSERT_FALSE(res.has_value());
        EXPECT_EQ(res.error().error_code, ParsingError::eValue::DeviceTopicMismatch);
        rejected++;
    }

    {
        const std::string topic = messages[7]["topic"].get<std::string>();
        auto res = parsing::decode<double>(topic, extractRawPayload(messages[7]), trace);
        ASSERT_TRUE(res.has_value());
        ASSERT_TRUE(std::holds_alternative<DeviceStatus>(res.value()));
        accepted++;
    }

    EXPECT_EQ(accepted, all["expected"]["accepted"].get<std::size_t>());
    EXPECT_EQ(rejected, all["expected"]["rejected"].get<std::size_t>());
}

TEST_F(DecodeTest, ParallelDecodeShouldBeThreadSafe) {
    const nlohmann::json all = load_scenario(one);
    const auto& messages = all["messages"];

    struct Input {
        std::string topic;
        std::string raw;
    };

    std::vector<Input> inputs;
    constexpr std::size_t repetitions = 250;
    inputs.reserve(messages.size() * repetitions);

    for (std::size_t r = 0; r < repetitions; ++r)
        for (const auto& m : messages)
            inputs.push_back({m["topic"].get<std::string>(), extractRawPayload(m)});

    std::atomic<std::size_t> next_idx{0};
    std::atomic<std::size_t> telemetry_count{0};
    std::atomic<std::size_t> status_count{0};

    const unsigned int num_threads = std::max(2u, std::thread::hardware_concurrency());
    {
        std::vector<std::jthread> workers;
        workers.reserve(num_threads);

        for (unsigned int t = 0; t < num_threads; ++t) {
            workers.emplace_back([&]() {
                while (true) {
                    const std::size_t i = next_idx.fetch_add(1, std::memory_order_relaxed);
                    if (i >= inputs.size()) break;

                    auto res = parsing::decode<double>(inputs[i].topic, inputs[i].raw, "Parallel decode");
                    if (res.has_value()) {
                        if (std::holds_alternative<Payload<double>>(res.value()))
                            telemetry_count.fetch_add(1, std::memory_order_relaxed);
                        else
                            status_count.fetch_add(1, std::memory_order_relaxed);
                    }
                }
            });
        }
    }

    EXPECT_EQ(telemetry_count.load(), all["expected"]["telemetry_count"].get<std::size_t>() * repetitions);
    EXPECT_EQ(status_count.load(), all["expected"]["status_count"].get<std::size_t>() * repetitions);
}