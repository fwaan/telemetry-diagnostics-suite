#include "AnalysisStrategy.hpp"
#include <algorithm>
#include <cmath>

namespace analysis {
    void MinMax::add(const Sample<double>& sample) {
        const double v = sample.value;
        if (n_ == 0) {
            min_ = v;
            max_ = v;
        } else {
            min_ = std::min(min_, v);
            max_ = std::max(max_, v);
        }
        ++n_;
    }

    AnalysisResult MinMax::analysis() const {
        AnalysisResult r;
        if (n_ > 0) {
            r.min = min_;
            r.max = max_;
        }
        return r;
    }

    void MinMax::reset() {
        n_ = 0;
        min_ = 0.0;
        max_ = 0.0;
    }



    void MeanStdDev::add(const Sample<double>& sample) {
        add(sample.value);
    }

    void MeanStdDev::add(double value) {
        ++n_;
        const double delta = value - mean_;
        mean_ += delta / static_cast<double>(n_);
        m2_ += delta * (value - mean_);
    }

    double MeanStdDev::stdDev() const {
        return n_ > 1 ? std::sqrt(m2_ / static_cast<double>(n_ - 1)) : 0.0;
    }

    AnalysisResult MeanStdDev::analysis() const {
        AnalysisResult r;
        if (n_ > 0)
            r.mean = mean_;
        if (n_ > 1)
            r.std_dev = stdDev();
        return r;
    }

    void MeanStdDev::reset() {
        n_ = 0;
        mean_ = 0.0;
        m2_ = 0.0;
    }

    void Median::add(const Sample<double>& sample) {
        values_.push_back(sample.value);
    }

    AnalysisResult Median::analysis() const {
        AnalysisResult r;
        if (values_.empty())
            return r;

        std::vector<double> v = values_;
        const std::size_t mid = v.size() / 2;
        std::nth_element(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(mid), v.end());
        double median = v[mid];
        if (v.size() % 2 == 0) {
            const double lower = *std::max_element(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(mid));
            median = (median + lower) / 2.0;
        }
        r.median = median;
        return r;
    }

    void Median::reset() {
        values_.clear();
    }



    PeakDetector::PeakDetector(double k, std::uint64_t warmup) : k_(k), warmup_(warmup) {}

    void PeakDetector::add(const Sample<double>& sample) {
        const double v = sample.value;
        if (stats_.count() >= warmup_) {
            const double sd = stats_.stdDev();
            if (sd > 0.0 && std::abs(v - stats_.mean()) > k_ * sd)
                peaks_.push_back(v);
        }
        stats_.add(v);
    }

    AnalysisResult PeakDetector::analysis() const {
        AnalysisResult r;
        r.peaks = peaks_;
        return r;
    }

    void PeakDetector::reset() {
        stats_.reset();
        peaks_.clear();
    }
}