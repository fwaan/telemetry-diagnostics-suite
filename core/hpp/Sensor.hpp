#pragma once
#include<string>
#include"SensorKey.hpp"
#include"UnitOfMeasurementRegistry.hpp"
#include"ISensor.hpp"

/**
 * @author fwaan, giam3tta
 * @struct
 * 
 * @brief represents a sensor in the system
 * @details a sensor is uniquely identified by its key @see SensorKey
 * 
 * @implements ISensor for amorphous data structures of sensors
 * @see ISensor
 * 
 * @warning coherence on data when creating is delegated to the creator
 * @tparam type detected by the sensor, MUST IMPLEMENT COMPARISON OPERATORS 
 */

template <typename T>
class Sensor: public ISensor{
    SensorKey key;
    unit_of_measurement_id_t unit;
    std::string measurement;
    T min;
    T max;

public:
    Sensor(SensorKey key, unit_of_measurement_id_t unit, std::string measurement, T min, T max)
        :key(std::move(key)), unit(unit), measurement(std::move(measurement)), min(std::move(min)), max(std::move(max)){}

    inline const SensorKey& getKey() const override { return key; }
    inline const unit_of_measurement_id_t getUnit() const override { return unit; }
    inline const std::string& getMeasurement() const override { return measurement; }
    inline const T& getMin() const { return min; }
    inline const T& getMax() const { return max; }

    inline void setMin(const T& m){ min = m; } 
    inline void setMax(const T& m){ max = m; } 
    
    inline bool operator==(const ISensor& other) const override { return key == other.getKey(); }
    inline bool operator==(const SensorKey& key) const override { return this->key == key; }

    inline std::unique_ptr<ISensor> clone() const override() { return std::make_unique<Sensor<T>>(*this); }
};