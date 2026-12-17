#include <gtest/gtest.h>
#include "MongoConnection.hpp"
#include "MongoSampleRepository.hpp"
#include "MongoEventRepository.hpp"

namespace {
    // separate database, so the tests do not dirty the real data
    constexpr const char* kUri = "mongodb://127.0.0.1:27017/?serverSelectionTimeoutMS=2000";
    constexpr const char* kDb = "aeromonitor_test";

    int64_t countDocuments(MongoConnection& conn, const char* collection) {
        auto client = conn.acquire();
        mongoc_collection_t* coll = mongoc_client_get_collection(client.get(), kDb, collection);
        bson_t filter = BSON_INITIALIZER;
        bson_error_t error;
        const int64_t n = mongoc_collection_count_documents(coll, &filter, nullptr, nullptr, nullptr, &error);
        bson_destroy(&filter);
        mongoc_collection_destroy(coll);
        return n;
    }

    void dropCollection(MongoConnection& conn, const char* collection) {
        auto client = conn.acquire();
        mongoc_collection_t* coll = mongoc_client_get_collection(client.get(), kDb, collection);
        bson_error_t error;
        mongoc_collection_drop(coll, &error); // fails if it does not exist, it is fine
        mongoc_collection_destroy(coll);
    }
}

class MongoRepositoryTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() { conn = new MongoConnection(kUri, kDb); }
    static void TearDownTestSuite() { delete conn; conn = nullptr; }

    void SetUp() override {
        if (!conn->ping()) GTEST_SKIP() << "MongoDB is not running on localhost:27017";
        dropCollection(*conn, "samples");
        dropCollection(*conn, "events");
    }

    static MongoConnection* conn;
};

MongoConnection* MongoRepositoryTest::conn = nullptr;

TEST_F(MongoRepositoryTest, SavesSampleBatch) {
    MongoSampleRepository repo(*conn);
    const auto now = std::chrono::system_clock::now();

    std::vector<Sample<double>> samples = {
        {{"dev1", "temp"}, now, now, 21.5},
        {{"dev1", "temp"}, now, now, 22.0},
        {{"dev1", "press"}, now, now, 1013.0},
    };
    repo.saveBatch(samples);

    EXPECT_EQ(countDocuments(*conn, "samples"), 3);
}

TEST_F(MongoRepositoryTest, EmptyBatchDoesNothing) {
    MongoSampleRepository repo(*conn);
    repo.saveBatch({});
    EXPECT_EQ(countDocuments(*conn, "samples"), 0);
}

TEST_F(MongoRepositoryTest, SavesEvents) {
    MongoEventRepository repo(*conn);

    analysis::Event e;
    e.key = {"dev1", "temp"};
    e.from = analysis::SensorState::Ok;
    e.to = analysis::SensorState::Critical;
    e.value = 95.0;
    e.at = std::chrono::system_clock::now();
    e.message = "over limit";

    repo.saveAll({e, e});

    EXPECT_EQ(countDocuments(*conn, "events"), 2);
}