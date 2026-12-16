#pragma once
#include <optional>
#include <vector>

/**
* @struct AnalysisResult
* @brief AnalysisStrategy result: every strategy fills only their own fields
*/

struct AnalysisResult {
    std::optional<double> max;
    std::optional<double> min;
    std::optional<double> std_dev;
    std::optional<double> mean;
    std::optional<double> median;
    std::optional<std::vector<double>> peaks;
};