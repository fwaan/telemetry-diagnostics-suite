#pragma once
#include <chrono>
#include <vector>
#include "Sample.hpp"

/**
 * @class SampleRepository
 * @brief interface to save the received samples, the analysis should not know which database is used
 */

class SampleRepository {
    public:
    virtual ~SampleRepository() = default;
    virtual void saveBatch(const std::vector<Sample<double>>& samples) = 0;
};