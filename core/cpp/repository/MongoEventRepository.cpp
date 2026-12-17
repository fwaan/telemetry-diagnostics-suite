#include "MongoEventRepository.hpp"
#include <stdexcept>

namespace {
    int64_t toMillis(analysis::TimePoint tp) {
        return std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch()).count();
    }

    const char* toString(analysis::EventType t) {
        switch (t)
        {
            case analysis::EventType::StateChanged: return "STATE_CHANGED";
            case analysis::EventType::SessionStarted: return "SESSION_STARTED";
            case analysis::EventType::SessionEnded: return "SESSION_ENDED"; 
        }
        return "?";
    }
}

MongoEventRepository::MongoEventRepository(MongoConnection& connection) : connection_(connection) {}

void MongoEventRepository::saveAll(const std::vector<analysis::Event>& events) {
    if (events.empty()) return;

    MongoConnection::Client client = connection_.acquire();
    mongoc_collection_t* eventCollection = mongoc_client_get_collection(client.get(), connection_.database().c_str(), "events");

    mongoc_bulk_operation_t* eventBulk = mongoc_collection_create_bulk_operation_with_opts(eventCollection, nullptr);

    for (const auto& e : events) {
        bson_t* doc = bson_new();
        BSON_APPEND_UTF8(doc, "type", toString(e.type));
        bson_t meta;
        BSON_APPEND_DOCUMENT_BEGIN(doc, "meta", &meta);
        BSON_APPEND_UTF8(&meta, "device_id", e.key.device_id.c_str());
        BSON_APPEND_UTF8(&meta, "sensor_id", e.key.sensor_id.c_str());
        bson_append_document_end(doc, &meta);
        BSON_APPEND_UTF8(doc, "from", analysis::toString(e.from));
        BSON_APPEND_UTF8(doc, "to", analysis::toString(e.to));
        BSON_APPEND_DOUBLE(doc, "value", e.value);
        BSON_APPEND_DATE_TIME(doc, "at", toMillis(e.at));
        BSON_APPEND_UTF8(doc, "message", e.message.c_str());
        if (e.outcome)
            BSON_APPEND_UTF8(doc, "outcome", analysis::toString(*e.outcome));
        mongoc_bulk_operation_insert(eventBulk, doc);
        bson_destroy(doc);
    }

    bson_t reply;
    bson_error_t error;
    const bool ok = mongoc_bulk_operation_execute(eventBulk, &reply, &error) != 0;

    bson_destroy(&reply);
    mongoc_bulk_operation_destroy(eventBulk);
    mongoc_collection_destroy(eventCollection);
    
    if (!ok)
        throw std::runtime_error(std::string("Saving events failed: ") + error.message);
}