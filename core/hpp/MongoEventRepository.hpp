#pragma once
#include "EventRepository.hpp"
#include "MongoConnection.hpp"

/**
 * @class MongoEventRepository
 * @brief saves the analysis events in the "events" collection
 * 
 * @details document: { type, meta: { device_id, sensor_id}, from, to, value, at, message, outcome? }
 */

class MongoEventRepository : public EventRepository {
    public:
    explicit MongoEventRepository(MongoConnection& connection);
    void saveAll(const std::vector<analysis::Event>& events) override;

    private:
    MongoConnection& connection_;
};