#include<gtest/gtest.h>
#include<gmock/gmock.h>
#include<array>
#include<thread>
#include<vector>
#include<barrier>
#include"UnitOfMeasaurementRegistry.hpp"

using ::testing::Each;
using ::testing::Eq;
TEST(UnitMTest, idForSameUnitShouldBeTheSame){
    auto& ref = UnitOfMeasaurementRegistry::getInstance();
    std::string unit("°C");
    auto id1 = ref.getOrCreateId(unit);
    auto id2 = ref.getId(unit);
    auto id3 = ref.getId(unit);
    auto id4 = ref.getOrCreateId(unit);

    EXPECT_THAT((std::array{id1, id2.value(), id3.value(), id4}), Each(Eq(id1)));
}

TEST(UnitMTest, idForDifferentUnitsShouldBeDifferent){
    auto& ref = UnitOfMeasaurementRegistry::getInstance();
    std::string unit1("°C");
    std::string unit2("°F");
    auto id1 = ref.getOrCreateId(unit1);
    auto id2 = ref.getOrCreateId(unit2);

    EXPECT_NE(id1, id2);
}

TEST(UnitMTest, idShouldGiveOriginalStringBack){
    auto& ref = UnitOfMeasaurementRegistry::getInstance();
    std::string unit("J");
    auto id = ref.getOrCreateId(unit);
    auto test_value = ref.getUnit(id);

    EXPECT_EQ(test_value.has_value(), true);
    EXPECT_EQ(test_value.value(), unit);
}

TEST(UnitMTest, unknownUnitShouldNotBeFound){
    auto& ref = UnitOfMeasaurementRegistry::getInstance();
    std::string unit("J");
    unit_of_measaurement_id_t id = 0;

    auto test_id = ref.getId(unit);
    auto test_unit = ref.getUnit(id);

    EXPECT_EQ(test_id.has_value(), false);
    EXPECT_EQ(test_unit.has_value(), false);
}

TEST(UnitMTest, concurrentGetOrCreateSameUnitReturnsSameId){
    auto& ref = UnitOfMeasaurementRegistry::getInstance();
    constexpr uint8_t numThreads = 16;
    const std::string unit = "concurrent_test_kelvin";

    const auto initialCount = ref.getCount();
    std::vector<unit_of_measaurement_id_t> results(numThreads);
    std::vector<std::thread> threads;
    threads.reserve(numThreads);

    std::barrier syncPoint(numThreads);
    for(uint8_t i = 0; i < numThreads; ++i)
        threads.emplace_back([&, i]() {
            syncPoint.arrive_and_wait();
            results[i] = ref.getOrCreateId(unit);
        });

    for(auto& t : threads)
        t.join();

    EXPECT_THAT(results, Each(Eq(results[0])));
    EXPECT_EQ(ref.getCount(), initialCount + 1);
}

TEST(UnitMTest, concurrentReadsAndWritesMantainConsistency){
    auto& ref = UnitOfMeasaurementRegistry::getInstance();
    constexpr uint8_t numWriters = 8;
    constexpr uint8_t numReaders = 8;
    constexpr uint8_t unitsPerWriter = 50;

    const std::string knownUnit = "base_pressure_hPa";
    const auto knownId = ref.getOrCreateId(knownUnit);
    const auto countBefore = ref.getCount();

    std::barrier syncPoint(numWriters + numReaders);
    std::vector<std::thread> threads;
    threads.reserve(numWriters + numReaders);

    for(uint8_t w = 0; w < numWriters; w++)
        threads.emplace_back([&, w]() {
            syncPoint.arrive_and_wait();
            for(uint8_t u = 0; u < unitsPerWriter; u++){
                std::string unitName = "thread_" + std::to_string(w) + "_unit_" + std::to_string(u);
                auto id = ref.getOrCreateId(unitName);

                auto reverseUnit = ref.getUnit(id);
                ASSERT_TRUE(reverseUnit.has_value());
                EXPECT_EQ(reverseUnit.value(), unitName);
            }
        });

    for(uint8_t r = 0; r < numReaders; r++)
        threads.emplace_back([&]() {
            syncPoint.arrive_and_wait();
            for(uint8_t iter = 0; iter < 200; iter++){
                auto id = ref.getId(knownUnit);
                ASSERT_TRUE(id.has_value());
                EXPECT_EQ(id.value(), knownId);

                auto name = ref.getUnit(knownId);
                ASSERT_TRUE(name.has_value());
                EXPECT_EQ(name.value(), knownUnit);

                EXPECT_GE(ref.getCount(), countBefore);
            }
        });

    for(auto& t: threads)
        t.join();

    EXPECT_EQ(ref.getCount(), countBefore + (numWriters * unitsPerWriter));
}