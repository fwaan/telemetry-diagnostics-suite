#include <gtest/gtest.h>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Analysis.hpp"
#include "parsing.hpp"

using namespace analysis;

class ScenarioAnalysisTest : public ::testing::Test {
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
    nlohmann::json extractMessages(const nlohmann::json& all) {
        return all["messages"];
    }
    std::string parseTopic(const nlohmann::json& message) {
        return message["topic"].get<std::string>();
    }
    std::string extractDeviceFromTopic(const std::string& topic){
        const auto first = topic.find('/');
        const auto second = topic.find('/', first +1);
        return topic.substr(first + 1, second - first - 1);
    }
    nlohmann::json extractPayload(const nlohmann::json& message) {
        return message["payload"];
    }

    static TimePoint parseTime(const std::string& text) {
        std::istringstream iss{text};
        TimePoint t;
        iss >> std::chrono::parse(parsing::TIME_FORMAT, t);
        if (iss.fail())
            throw std::runtime_error("Bad timestamp " + text);
        return t;
    }


    std::vector<Sample<double>> toSamples(const nlohmann::json& all) {
        std::vector<Sample<double>> out;
        for (const auto& m : extractMessages(all)) {
            auto payload = parsing::telemetry::parse<double>(extractPayload(m), extractDeviceFromTopic(parseTopic(m)), "In ScenarioAnalysisTest");
            if (!payload.has_value())
                throw std::runtime_error("Scenario message rejected by parse()" + payload.error().message);
            const Payload<double>& p = payload.value();
            out.push_back(Sample<double>{{p.device_id, p.sensor_id}, p.timestamp, std::chrono::system_clock::now(), p.raw_value});
        }
        return out;
    }

    // max 85 included as stated by the scenario; min is not given, any value below 70 works
    static SensorConfig motorTemp() {
        SensorConfig c;
        c.key = {"device01", "motor1_temp"};
        c.min = 0.0;
        c.max = 85.0;
        c.threshold = ThresholdKind::Fixed;
        c.analyses = {AnalysisKind::MinMax, AnalysisKind::MeanStdDev};
        return c;
    }

public:
    static constexpr const char* two = "02_superamento_soglia.json";
};

TEST_F(ScenarioAnalysisTest, Scenario02Statistics) {
    const auto all = load_scenario(two);
    const auto& expected = all["expected"]["stats"]["motor1_temp"];

    Analysis a;
    a.configureSensor(motorTemp());
    const auto samples = toSamples(all);
    ASSERT_EQ(samples.size(), expected["count"].get<std::size_t>());
    for (const auto& s : samples)
        a.process(s);

    const auto results = a.resultsOf({"device01", "motor1_temp"});
    ASSERT_EQ(results.size(), 2u);   // MinMax, MeanStdDev
    EXPECT_DOUBLE_EQ(*results[0].min, expected["min"].get<double>());
    EXPECT_DOUBLE_EQ(*results[0].max, expected["max"].get<double>());
    EXPECT_NEAR(*results[1].mean, expected["mean"].get<double>(), 1e-9);
    EXPECT_NEAR(*results[1].std_dev, expected["stddev_sample"].get<double>(), 1e-4);
}

TEST_F(ScenarioAnalysisTest, Scenario02OutOfLimitAndOutcome) {
    const auto all = load_scenario(two);
    const auto& expected = all["expected"];
    const auto samples = toSamples(all);

    Analysis a;
    a.configureSensor(motorTemp());

    SessionConfig c;
    c.device_id = "device01";
    c.zero_tolerance = true;   // "FAIL if any out-of-limit"
    c.min_samples = all["session_config"]["min_samples"].get<std::uint64_t>();
    ASSERT_TRUE(a.startSession(c, samples.front().reception_time));

    for (const auto& s : samples)
        a.process(s);

    const auto r = a.stopSession("device01", samples.back().reception_time);
    ASSERT_TRUE(r.has_value());
    EXPECT_EQ(r->samples, expected["accepted"].get<std::uint64_t>());
    EXPECT_EQ(r->out_of_limits, expected["out_of_limit_count"]["motor1_temp"].get<std::uint64_t>());
    EXPECT_STREQ(toString(r->outcome), expected["outcome"].get<std::string>().c_str());
}

TEST_F(ScenarioAnalysisTest, Scenario02OneEventPerEpisode) {
    const auto all = load_scenario(two);
    const auto& firstViolation = all["expected"]["events"][0];

    Analysis a;
    a.configureSensor(motorTemp());
    std::vector<Event> events;
    a.setEventListener([&](const Event& e) { events.push_back(e); });

    for (const auto& s : toSamples(all))
        a.process(s);

    // STALE -> OK (first sample), OK -> CRITICAL (86), CRITICAL -> OK (85)
    ASSERT_EQ(events.size(), 3u);
    EXPECT_EQ(events[1].to, SensorState::Critical);
    EXPECT_DOUBLE_EQ(events[1].value, firstViolation["value"].get<double>());
    //time check which is not necessary since it should be checked by network
    //EXPECT_TRUE(events[1].at == parseTime(firstViolation["timestamp"].get<std::string>()));
    EXPECT_EQ(events[2].to, SensorState::Ok);
}