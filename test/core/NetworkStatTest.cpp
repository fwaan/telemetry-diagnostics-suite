#include<gtest/gtest.h>
#include<nlohmann/json.hpp>
#include<fstream>
#include<thread>
#include<filesystem>
#include<vector>
#include<atomic>
#include<barrier>
#include"NetworkStat.hpp"

using json = nlohmann::json;


namespace {

    PacketType parsePacketType(const std::string& str) {
        if (str == "VALID")    return PacketType::VALID;
        if (str == "INVALID")  return PacketType::INVALID;
        if (str == "REPEATED") return PacketType::REPEATED;
        if (str == "MISSING")  return PacketType::MISSING;
        if (str == "LATE")     return PacketType::LATE;
        return static_cast<PacketType>(255); // Triggera INVALID_PACKET_TYPE
    }

} 

class NetworkStatTest : public ::testing::Test{
protected:
    NetworkStat stat;
    json test_data;

    void SetUp() override{
        const std::filesystem::path full_path = std::filesystem::path(TEST_SCENARIOS_DIR) / "01NT_nominale.json";
        std::ifstream file(full_path);
        ASSERT_TRUE(file.is_open());
        file >> test_data;
    }
};

TEST_F(NetworkStatTest, TrackCreationAndIdempotency){
    for(const auto& dev: test_data["devices"]){
        std::string dev_id = dev["device_id"];

        EXPECT_TRUE(stat.createTrack(dev_id));
        EXPECT_FALSE(stat.createTrack(dev_id));

        for(const auto& sens_id: dev["sensors"]){
            SensorKey s{ dev_id, sens_id.get<std::string>() };
            EXPECT_EQ(stat.createTrack(s), SensorTrackCreationOutcome::OK);
        }
    }

    SensorKey orphan_key{ "device_fantasma", "sens_01" };
    EXPECT_EQ(stat.createTrack(orphan_key), SensorTrackCreationOutcome::DEVICE_NOT_FOUND);
}

TEST_F(NetworkStatTest, TrafficIngestionAndSnapshotFromJson){
    for (const auto& dev : test_data["devices"]) {
        std::string dev_id = dev["device_id"];
        ASSERT_TRUE(stat.createTrack(dev_id));

        for (const auto& sens_id : dev["sensors"]) {
            ASSERT_EQ(stat.createTrack(SensorKey{dev_id, sens_id}), SensorTrackCreationOutcome::OK);
        }

        EXPECT_TRUE(stat.addUnroutable(dev_id, dev["unroutable_packets"].get<std::uint64_t>()));

        for (const auto& pkt : dev["traffic"]) {
            SensorKey key{dev_id, pkt["sensor_id"]};
            PacketType type = parsePacketType(pkt["type"]);
            std::uint64_t count = pkt["count"];
            EXPECT_EQ(stat.add(key, type, count), StatCounterCreationOutcome::OK);
        }

    }
    std::chrono::system_clock::time_point ts{};
    auto before = std::chrono::system_clock::now();
    StatSnapshot sys_snap = stat.snapshot(&ts);
    auto after = std::chrono::system_clock::now();

    EXPECT_GE(ts, before);
    EXPECT_LE(ts, after);
    EXPECT_EQ(sys_snap.uncategorized.size(), 2);
    EXPECT_EQ(sys_snap.sensors_matrix.size(), 4);
    EXPECT_EQ(sys_snap.uncategorized["gateway_napoli_01"], 15);;

    SensorKey temp_key { "gateway_napoli_01", "temp_01" };
    auto temp_snap = stat.snapshot(temp_key);
    ASSERT_TRUE(temp_snap.has_value());
    EXPECT_EQ((*temp_snap)[static_cast<std::size_t>(PacketType::VALID)], 100);
    EXPECT_EQ((*temp_snap)[static_cast<std::size_t>(PacketType::LATE)], 4);
    EXPECT_EQ((*temp_snap)[static_cast<std::size_t>(PacketType::MISSING)], 0);

    auto dev_snap = stat.snapshot("gateway_roma_02");
    ASSERT_TRUE(dev_snap.has_value());
    EXPECT_EQ(dev_snap->uncategorized, 3);
    EXPECT_EQ(dev_snap->sensor_matrix["gps_01"][static_cast<std::size_t>(PacketType::VALID)], 500);
}

TEST(NetworkStatThreadsTest, CreationShouldBeCorrect){
    NetworkStat stat;
    stat.createTrack("dev_1");
    stat.createTrack(SensorKey{"dev_1", "sens_1"});

    EXPECT_EQ(stat.add(SensorKey{"no_dev", "sens_1"}, PacketType::VALID), StatCounterCreationOutcome::DEVICE_NOT_FOUND);
    EXPECT_FALSE(stat.addUnroutable("no_dev", 5));
    EXPECT_FALSE(stat.snapshot("no_dev").has_value());

    EXPECT_EQ(stat.add(SensorKey{"dev_1", "no_sens"}, PacketType::VALID), StatCounterCreationOutcome::SENSOR_NOT_FOUND);
    EXPECT_FALSE(stat.snapshot(SensorKey{"dev_1", "no_sens"}).has_value());

    EXPECT_EQ(stat.add(SensorKey{"dev_1", "sens_1"}, static_cast<PacketType>(-1)), StatCounterCreationOutcome::INVALID_PACKET_TYPE);
    EXPECT_EQ(stat.add(SensorKey{"dev_1", "sens_1"}, static_cast<PacketType>(99)), StatCounterCreationOutcome::INVALID_PACKET_TYPE);
    
}

TEST_F(NetworkStatTest, HighContentionConcurrencyShouldProduceValidResults){
    const std::string dev_id = "stress_dev";
    const SensorKey key{dev_id, "stess_sens"};

    ASSERT_TRUE(stat.createTrack(dev_id));
    ASSERT_EQ(stat.createTrack(key), SensorTrackCreationOutcome::OK);

    constexpr std::uint8_t NUM_WRITERS = 8;
    constexpr std::uint8_t NUM_READERS = 4;
    constexpr std::uint64_t OPS_PER_WRITER = 50.000;

    std::atomic<bool> stop_readers{false};
    std::barrier sync_point(NUM_WRITERS + NUM_READERS);
    std::vector<std::thread> threads;

    for(std::size_t r = 0; r < NUM_READERS; r++)
        threads.emplace_back([&]() {
            sync_point.arrive_and_wait();
            std::uint64_t prev_valid = 0;
            while(!stop_readers.load(std::memory_order_acquire)){
                auto snap = stat.snapshot(key);
                ASSERT_TRUE(snap.has_value());

                std::uint64_t curr_valid = (*snap)[static_cast<std::size_t>(PacketType::VALID)];
                EXPECT_GE(curr_valid, prev_valid);
                prev_valid = curr_valid;

                auto full = stat.snapshot();
                EXPECT_EQ(full.uncategorized.size(), 1);
            }
        });


    for(std::size_t w = 0; w < NUM_WRITERS; w++)
        threads.emplace_back([&]() {
            sync_point.arrive_and_wait();
            for(std::uint64_t i = 0; i < OPS_PER_WRITER; i++){
                stat.add(key, PacketType::VALID, 1);
                stat.add(key, PacketType::LATE, 2);
                stat.addUnroutable(dev_id, 1);
            }
        });

    for(std::size_t i = NUM_READERS; i < NUM_WRITERS + NUM_READERS; i++)
        threads[i].join();
    stop_readers.store(true, std::memory_order_release);
    for(std::size_t i = 0; i < NUM_READERS; i++)
        threads[i].join();

    auto final_dev = stat.snapshot(dev_id);
    ASSERT_TRUE(final_dev.has_value());
    EXPECT_EQ(final_dev->uncategorized, NUM_WRITERS * OPS_PER_WRITER);

    const auto& sens_vec = final_dev->sensor_matrix.at("stess_sens");
    EXPECT_EQ(sens_vec[static_cast<std::size_t>(PacketType::VALID)], NUM_WRITERS * OPS_PER_WRITER);
    EXPECT_EQ(sens_vec[static_cast<std::size_t>(PacketType::LATE)],  NUM_WRITERS * OPS_PER_WRITER * 2);
}

TEST(NetworkStatThreadTest, DynamicRegistrationShouldBeThreadSafe){
    NetworkStat stat;
    constexpr std::uint8_t NUM_DYNAMIC_DEVICES = 100;
    constexpr std::uint8_t SENSORS_PER_DEVICE = 10;

    std::atomic<bool> done{false};
    std::atomic<std::uint64_t> successful_adds{0};

    std::thread registration([&]() {
        for(std::size_t d = 0; d < NUM_DYNAMIC_DEVICES; d++){
            std::string dev_id = "dyn_dev_" + std::to_string(d);
            stat.createTrack(dev_id);
            for(std::size_t s = 0; s < SENSORS_PER_DEVICE; s++)
                stat.createTrack(SensorKey{dev_id, "sens_" + std::to_string(s)});
        }
        done.store(true, std::memory_order_release);
    });

    auto worker_fn = [&]() {
        while(!done.load(std::memory_order_acquire))
            for(std::size_t d = 0; d < NUM_DYNAMIC_DEVICES; d++){
                SensorKey k{"dyn_dev_" + std::to_string(d), "sens_0"};
                if(stat.add(k, PacketType::VALID, 1) == StatCounterCreationOutcome::OK)
                    successful_adds.fetch_add(1, std::memory_order_relaxed);
            }
    };

    std::thread observer([&]() {
        auto snap = stat.snapshot();
        EXPECT_LE(snap.uncategorized.size(), NUM_DYNAMIC_DEVICES);
    });

    std::thread w1(worker_fn);
    std::thread w2(worker_fn);

    registration.join();
    w1.join();
    w2.join();
    observer.join();
}
