#include "MongoSampleRepository.hpp"
#include <stdexcept>

namespace {
    int64_t toMillis(std::chrono::system_clock::time_point tp) {
        return std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch()).count();
    }
}

MongoSampleRepository::MongoSampleRepository(MongoConnection& connection) : connection_(connection) {}

void MongoSampleRepository::saveBatch(const std::vector<Sample<double>>& samples) {
    // maybe add an unexpected or something like that
    if (samples.empty()) return;

    MongoConnection::Client client = connection_.acquire();
    mongoc_collection_t* sampleCollection = mongoc_client_get_collection(client.get(), connection_.database().c_str(), "samples");

    mongoc_bulk_operation_t* sampleBulk = mongoc_collection_create_bulk_operation_with_opts(sampleCollection, nullptr);

    for (const auto& s : samples) {
        bson_t* doc = bson_new();
        bson_t meta;
        BSON_APPEND_DOCUMENT_BEGIN(doc, "meta", &meta);
        BSON_APPEND_UTF8(&meta, "device_id", s.key.device_id.c_str());
        BSON_APPEND_UTF8(&meta, "sensor_id", s.key.sensor_id.c_str());
        bson_append_document_end(doc, &meta);
        BSON_APPEND_DOUBLE(doc, "value", s.value);
        BSON_APPEND_DATE_TIME(doc, "sent_at", toMillis(s.timestamp));
        BSON_APPEND_DATE_TIME(doc, "received_at", toMillis(s.reception_time));
        mongoc_bulk_operation_insert(sampleBulk, doc);
        bson_destroy(doc);
    }

    bson_t reply;
    bson_error_t error;
    const bool ok = mongoc_bulk_operation_execute(sampleBulk, &reply, &error);

    bson_destroy(&reply);
    mongoc_bulk_operation_destroy(sampleBulk);
    mongoc_collection_destroy(sampleCollection);

    if (!ok)
    throw std::runtime_error(std::string("Saving samples failed: ") + error.message);
}