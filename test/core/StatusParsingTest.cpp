#include <gtest/gtest.h>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include <nlohmann/json.hpp>
#include "parsing.hpp"


class StatusParsingTest : public ::testing::Test{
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
    std::string extractDeviceFromTopic(const std::string& topic){
        const auto first = topic.find('/');
        const auto second = topic.find('/', first +1);
        return topic.substr(first + 1, second - first - 1);
    }
    std::string extractRawPayload(const nlohmann::json& message) const {
        const auto& pl = message["payload"];
        return pl.is_string() ? pl.get<std::string>() : pl.dump();
    }
    void EXPECT_EQST(const DeviceStatus& status, const nlohmann::json& st){
        EXPECT_EQ(status.device_id, st[parsing::FIELD_DEVICE_ID].get<std::string>());
        EXPECT_EQ(toString(status.s), st[parsing::FIELD_STATUS].get<std::string>());
        std::istringstream iss{st[parsing::FIELD_SENT_TIMESTAMP].get<std::string>()};
        std::chrono::system_clock::time_point sent_time;
        iss >> std::chrono::parse(parsing::TIME_FORMAT, sent_time);
        ASSERT_TRUE(!iss.fail() && iss.peek() == std::istringstream::traits_type::eof());
        EXPECT_EQ(status.timestamp, sent_time);
    }

    static constexpr const char* one = "01S_status_check.json";
    static constexpr const char* two = "02S_status_malformed.json";
};

TEST_F(StatusParsingTest, ShouldParseAllAndCountOnlineAndOffline){
    const nlohmann::json all = load_scenario(one);
    const nlohmann::json messages = extractMessages(all);
    const std::string trace = "In test function: [ShouldParseAllAndCountOnlineAndOffline]";

    std::uint8_t valid = 0;
    std::uint8_t online_count = 0;
    std::uint8_t offline_count = 0;

    for(const auto& m: messages){
        const std::string topic = parseTopic(m);
        const std::string device = extractDeviceFromTopic(topic);
        const nlohmann::json pl = extractPayload(m);

        auto status_wrapper = parsing::status::parse(pl, device, trace);

        ASSERT_TRUE(status_wrapper.has_value());
        valid++;

        const DeviceStatus& status = status_wrapper.value();
        EXPECT_EQST(status, pl);

        if (status.s == device_status::ONLINE)
            online_count++;
        else //validity is checked in parse
            offline_count++;
    }

    EXPECT_EQ(valid, all["expected"]["accepted"].get<std::uint8_t>());
    EXPECT_EQ(online_count, all["expected"]["online"].get<std::uint8_t>());
    EXPECT_EQ(offline_count, all["expected"]["offline"].get<std::uint8_t>());
}

TEST_F(StatusParsingTest, ShouldOnlyParseValid){
    const nlohmann::json all = load_scenario(two);
    const nlohmann::json messages = extractMessages(all);
    const std::string trace = "In test function: [ShouldOnlyParseValid]";

    std::uint8_t accepted = 0;
    std::uint8_t rejected = 0;

    for(const auto& m: messages){
        const std::string topic = parseTopic(m);
        const std::string device = extractDeviceFromTopic(topic);
        const nlohmann::json pl = extractPayload(m);

        auto status_wrapper = parsing::status::parse(pl, device, trace);

        if(status_wrapper.has_value()){
            accepted++;
            EXPECT_EQST(status_wrapper.value(), pl);
        }
        else
            rejected++;
    }
    EXPECT_EQ(accepted, all["expected"]["accepted"].get<std::uint8_t>());
    EXPECT_EQ(rejected, all["expected"]["rejected"].get<std::uint8_t>());
}

TEST_F(StatusParsingTest, ParallelParsingShouldBeThreadSafe){
    const nlohmann::json all = load_scenario(one);
    const nlohmann::json messages = extractMessages(all);

    struct TestCase{
        std::string device;
        nlohmann::json expected_pl;
    };

    std::vector<TestCase> inputs;

    constexpr std::size_t repetitions = 250;
    inputs.reserve(messages.size() * repetitions);

    for(std::size_t r = 0; r < repetitions; r++)
        for(const auto& m: messages)
            inputs.push_back({
                extractDeviceFromTopic(parseTopic(m)),
                extractPayload(m)
            });


    using ParseResult = std::expected<DeviceStatus, ParsingError::ErrorInfo>;
    std::vector<ParseResult> results(
        inputs.size(),
        std::unexpected(ParsingError::emptyPayload().msg("Placeholder"))
    );

    std::atomic<std::size_t> next_idx{0};
    std::atomic<std::uint64_t> valid_count{0};
    std::atomic<std::uint64_t> online_count{0};
    std::atomic<std::uint64_t> offline_count{0};

    const unsigned int num_threads = std::max(2u, std::thread::hardware_concurrency());


    {
        std::vector<std::jthread> workers;
        workers.reserve(num_threads);

        for(unsigned int t = 0; t < num_threads; t++)
            workers.emplace_back([&]() {
                while(true){
                    const std::size_t i = next_idx.fetch_add(1, std::memory_order_relaxed);
                    if(i >= inputs.size()) break;

                    auto res = parsing::status::parse(
                        inputs[i].expected_pl,
                        inputs[i].device,
                        "Parallel status worker"
                    );

                    if(res.has_value()){
                        valid_count.fetch_add(1, std::memory_order_relaxed);
                        if(res->s == device_status::ONLINE)
                            online_count.fetch_add(1, std::memory_order_relaxed);
                        else
                            offline_count.fetch_add(1, std::memory_order_relaxed);
                    }
                    results[i] = std::move(res);
                }

            });

    }

    EXPECT_EQ(valid_count.load(), all["expected"]["accepted"].get<std::uint64_t>() * repetitions);
    EXPECT_EQ(online_count.load(), all["expected"]["online"].get<std::uint64_t>() * repetitions);
    EXPECT_EQ(offline_count.load(), all["expected"]["offline"].get<std::uint64_t>() * repetitions);
}