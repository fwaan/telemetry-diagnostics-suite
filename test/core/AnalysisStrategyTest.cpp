#include <gtest/gtest.h>
#include "analysis/AnalysisStrategy.hpp"
#include "TestHelpers.hpp"

using namespace analysis;
using testutil::sample;

TEST(MinMaxTest, EmptyHasNoValues) {
    MinMax m;
    const auto r = m.analysis();
    EXPECT_FALSE(r.min.has_value());
    EXPECT_FALSE(r.max.has_value());
}

TEST(MinMaxTest, TracksMinAndMax) {
    MinMax m;
    for (double v : {5.0, -2.0, 9.5, 3.0})
        m.add(sample("D", "S", v));
    const auto r = m.analysis();
    EXPECT_DOUBLE_EQ(*r.min, -2.0);
    EXPECT_DOUBLE_EQ(*r.max, 9.5);
}

TEST(MeanStdDevTest, KnownValues) {
    MeanStdDev m;
    for (double v : {2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0})
        m.add(sample("D", "S", v));
    const auto r = m.analysis();
    EXPECT_DOUBLE_EQ(*r.mean, 5.0);
    EXPECT_NEAR(*r.std_dev, 2.138089935, 1e-9);   // deviazione campionaria (n-1)
}

TEST(MeanStdDevTest, SingleValueHasNoStdDev) {
    MeanStdDev m;
    m.add(sample("D", "S", 3.0));
    const auto r = m.analysis();
    EXPECT_DOUBLE_EQ(*r.mean, 3.0);
    EXPECT_FALSE(r.std_dev.has_value());
}

TEST(MedianTest, OddAndEven) {
    Median m;
    for (double v : {7.0, 1.0, 3.0})
        m.add(sample("D", "S", v));
    EXPECT_DOUBLE_EQ(*m.analysis().median, 3.0);

    m.add(sample("D", "S", 5.0));   // 1 3 5 7
    EXPECT_DOUBLE_EQ(*m.analysis().median, 4.0);
}

TEST(PeakDetectorTest, FindsSpike) {
    PeakDetector p(3.0, 10);
    for (int i = 0; i < 20; ++i)
        p.add(sample("D", "S", 10.0 + (i % 2 ? 0.1 : -0.1)));
    p.add(sample("D", "S", 50.0));
    const auto peaks = *p.analysis().peaks;
    ASSERT_EQ(peaks.size(), 1u);
    EXPECT_DOUBLE_EQ(peaks[0], 50.0);
}

TEST(StrategyTest, ResetClearsState) {
    MeanStdDev m;
    m.add(sample("D", "S", 10.0));
    m.reset();
    EXPECT_FALSE(m.analysis().mean.has_value());
}