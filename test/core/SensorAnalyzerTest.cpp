#include <gtest/gtest.h>
#include "analysis/SensorAnalyzer.hpp"
#include "TestHelpers.hpp"

using namespace analysis;
using namespace std::chrono_literals;
using testutil::sample;
using testutil::t0;

namespace {
SensorAnalyzer makeAnalyzer() {
    std::vector<std::unique_ptr<AnalysisStrategy>> strategies;
    strategies.push_back(std::make_unique<MinMax>());
    return SensorAnalyzer({"D", "S"}, 0.0, 10.0, std::make_unique<FixedLimits>(), std::move(strategies));
}
}

TEST(SensorAnalyzerTest, EventOnlyWhenStateChanges) {
    auto a = makeAnalyzer();
    std::vector<Event> events;

    a.process(sample("D", "S", 5.0), events);    // OFFLINE -> OK
    a.process(sample("D", "S", 6.0), events);    // resta OK
    a.process(sample("D", "S", 12.0), events);   // OK -> CRITICAL
    a.process(sample("D", "S", 13.0), events);   // resta CRITICAL

    ASSERT_EQ(events.size(), 2u);
    EXPECT_EQ(events[0].to, SensorState::Ok);
    EXPECT_EQ(events[1].from, SensorState::Ok);
    EXPECT_EQ(events[1].to, SensorState::Critical);
    EXPECT_DOUBLE_EQ(events[1].value, 12.0);
}

TEST(SensorAnalyzerTest, StaleThenOffline) {
    auto a = makeAnalyzer();
    std::vector<Event> events;
    a.process(sample("D", "S", 5.0, t0()), events);
    events.clear();

    a.checkTimeout(t0() + 2s, 3s, 10s, events);
    EXPECT_EQ(a.state(), SensorState::Ok);
    a.checkTimeout(t0() + 4s, 3s, 10s, events);
    EXPECT_EQ(a.state(), SensorState::Stale);
    a.checkTimeout(t0() + 11s, 3s, 10s, events);
    EXPECT_EQ(a.state(), SensorState::Offline);
    EXPECT_EQ(events.size(), 2u);
}

TEST(SensorAnalyzerTest, ResultsFromStrategies) {
    auto a = makeAnalyzer();
    std::vector<Event> events;
    a.process(sample("D", "S", 2.0), events);
    a.process(sample("D", "S", 8.0), events);
    const auto r = a.results();
    ASSERT_EQ(r.size(), 1u);
    EXPECT_DOUBLE_EQ(*r[0].min, 2.0);
    EXPECT_DOUBLE_EQ(*r[0].max, 8.0);
}
