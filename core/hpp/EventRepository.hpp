#pragma once
#include <vector>
#include "AnalysisTypes.hpp"

/**
 * @class EventRepository
 * @brief interface to save the events produced by the analysis (state changes, session start/end)
 */

class EventRepository {
    public:
    virtual ~EventRepository() = default;
    virtual void saveAll(const std::vector<analysis::Event>& events) = 0;
};