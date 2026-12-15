#include <gtest/gtest.h>
#include "analysis/StrategyFactory.hpp"
#include "analysis/TestSession.hpp"
#include "TestHelpers.hpp"

using namespace analysis;
using namespace std::chrono_literals;
using testutil::sample;
using testutil::t0;

namespace {
TestSession makeSession(const SessionConfig& c) {
    StrategyFactory f;
    return TestSession(c, {{"D", "A"}, {"D", "B"}}, t0(), f.makeCriteria(c), f.makeOutcome(c));
}
}

TEST(TestSessionTest, TimeLimit) {
    SessionConfig c;
    c.device_id = "D";
    c.duration = 60s;
    auto s = makeSession(c);
    EXPECT_FALSE(s.check(t0() + 59s));
    EXPECT_TRUE(s.check(t0() + 60s));
    EXPECT_EQ(s.stopReason(), "Time limit reached");
}

TEST(TestSessionTest, PacketCountPerSensor) {
    SessionConfig c;
    c.device_id = "D";
    c.packet_count = 2;
    c.packets_per_sensor = true;
    auto s = makeSession(c);
    s.onSample(sample("D", "A", 1.0), SensorState::Ok);
    s.onSample(sample("D", "A", 1.0), SensorState::Ok);
    EXPECT_FALSE(s.check(t0()));          // B non ha ancora 2 pacchetti
    s.onSample(sample("D", "B", 1.0), SensorState::Ok);
    s.onSample(sample("D", "B", 1.0), SensorState::Ok);
    EXPECT_TRUE(s.check(t0()));
}

TEST(TestSessionTest, AbortForcesFail) {
    SessionConfig c;
    c.device_id = "D";
    c.abort.push_back({{"D", "A"}, 0.0, 100.0});
    auto s = makeSession(c);
    s.onSample(sample("D", "A", 150.0), SensorState::Critical);
    EXPECT_TRUE(s.check(t0()));
    EXPECT_EQ(s.finish(), Outcome::Fail);
}

TEST(TestSessionTest, GapForcesInconclusive) {
    SessionConfig c;
    c.device_id = "D";
    c.max_gap = 5s;
    c.gap_per_sensor = true;
    auto s = makeSession(c);
    s.onSample(sample("D", "A", 1.0, t0() + 4s), SensorState::Ok);
    EXPECT_FALSE(s.check(t0() + 5s));
    EXPECT_TRUE(s.check(t0() + 6s));       // B non ha mai mandato nulla
    EXPECT_EQ(s.finish(), Outcome::Inconclusive);
}

TEST(TestSessionTest, PercentOutcome) {
    SessionConfig c;
    c.device_id = "D";
    auto s = makeSession(c);
    for (int i = 0; i < 19; ++i)
        s.onSample(sample("D", "A", 1.0), SensorState::Ok);
    s.onSample(sample("D", "A", 1.0), SensorState::Critical);   // 1/20 = 5%
    s.stopManually("Stopped by operator");
    EXPECT_EQ(s.finish(), Outcome::Pass);
}

TEST(TestSessionTest, TooFewSamplesIsInconclusive) {
    SessionConfig c;
    c.device_id = "D";
    auto s = makeSession(c);
    s.onSample(sample("D", "A", 1.0), SensorState::Ok);
    s.stopManually("Stopped by operator");
    EXPECT_EQ(s.finish(), Outcome::Inconclusive);
}
