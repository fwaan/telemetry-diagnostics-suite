#pragma once
#include <chrono>
#include <cstdint>
#include <vector>
#include "AnalysisResult.hpp"
#include "Sample.hpp"

namespace analysis {
    /**
    * @class AnalysisStrategy
    * @brief Strategy: statistical analysis of a sensor's samples
     */
    
    class AnalysisStrategy{
        public:
        virtual ~AnalysisStrategy() = default;
        virtual void add(const Sample<double>& sample) = 0;
        virtual AnalysisResult analysis() const = 0;
        virtual void reset() = 0;
    };

    class MinMax final : public AnalysisStrategy {
        public:
        void add(const Sample<double>& sample) override;
        AnalysisResult analysis() const override;
        void reset() override;

        private:
        std::uint64_t n_ = 0;
        double min_ = 0.0;
        double max_ = 0.0;
    };

    class MeanStdDev final : public AnalysisStrategy {
        public:
        void add(const Sample<double>& sample) override;
        AnalysisResult analysis() const override;
        void reset() override;

        void add(double value);
        std::uint64_t count() const { return n_; }
        double mean() const { return mean_; }
        double stdDev() const;

        private:
        std::uint64_t n_ = 0;
        double mean_ = 0.0;
        double m2_ = 0.0;
    };

    class Median final : public AnalysisStrategy {
        public:
        void add(const Sample<double>& sample) override;
        AnalysisResult analysis() const override;
        void reset() override;

        private:
        std::vector<double> values_;
    };

    class PeakDetector final : public AnalysisStrategy {
        public:
        explicit PeakDetector(double k = 3.0, std::uint64_t warmup = 10);

        void add(const Sample<double>& sample) override;
        AnalysisResult analysis() const override;
        void reset() override;

        private:
        double k_;
        std::uint64_t warmup_;
        MeanStdDev stats_;
        std::vector<double> peaks_;
    };
}