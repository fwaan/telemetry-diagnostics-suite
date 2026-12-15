#include <gtest/gtest.h>
#include "analysis/ThresholdStrategy.hpp"

using namespace analysis;

TEST(FixedLimitsTest, InsideAndOutside) {
    FixedLimits f;
    EXPECT_EQ(f.evaluate(5.0, 0.0, 10.0), SensorState::Ok);
    EXPECT_EQ(f.evaluate(10.0, 0.0, 10.0), SensorState::Ok);
    EXPECT_EQ(f.evaluate(10.1, 0.0, 10.0), SensorState::Critical);
    EXPECT_EQ(f.evaluate(-0.1, 0.0, 10.0), SensorState::Critical);
}

TEST(MarginLimitsTest, WarningNearLimits) {
    MarginLimits m(0.10);   // 10% di un range 0..10 = 1
    EXPECT_EQ(m.evaluate(5.0, 0.0, 10.0), SensorState::Ok);
    EXPECT_EQ(m.evaluate(9.5, 0.0, 10.0), SensorState::Warning);
    EXPECT_EQ(m.evaluate(0.5, 0.0, 10.0), SensorState::Warning);
    EXPECT_EQ(m.evaluate(11.0, 0.0, 10.0), SensorState::Critical);
}

TEST(HysteresisTest, NoFlappingAroundLimit) {
    Hysteresis h(0.05);     // deve rientrare sotto 9.5 su un range 0..10
    EXPECT_EQ(h.evaluate(10.2, 0.0, 10.0), SensorState::Critical);
    EXPECT_EQ(h.evaluate(9.9, 0.0, 10.0), SensorState::Critical);   // dentro, ma non abbastanza
    EXPECT_EQ(h.evaluate(10.1, 0.0, 10.0), SensorState::Critical);
    EXPECT_EQ(h.evaluate(9.4, 0.0, 10.0), SensorState::Ok);         // rientrato davvero
}
