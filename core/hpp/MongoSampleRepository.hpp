#pragma once
#include "SampleRepository.hpp"
#include "MongoConnection.hpp"

/**
 * @class MongoSampleRepository
 * @brief saves the samples in the "samples" collection on mongodb
 * 
 * @details document: { meta: { device_id, sensor_id }, value, sent_at, received_at }
 */

class MongoSampleRepository : public SampleRepository {
    public:
    explicit MongoSampleRepository(MongoConnection& connection);
    void saveBatch(const std::vector<Sample<double>>& samples) override;

    private:
    MongoConnection& connection_;
};