#pragma once
#include<string>
#include"SensorKey.hpp"
#include"UnitOfMeasurementRegistry.hpp"

/**
 * @author giam3tta
 * @interface
 * @brief interface for using different sensors in the same data structure
 * 
 */

class ISensor{
public:
    virtual ~ISensor() = default;
    virtual const SensorKey& getKey() const = 0;
    virtual unit_of_measurement_id_t getUnit() const = 0;
    virtual const std::string& getMeasurement() const = 0;
    virtual bool operator==(const ISensor& other) const = 0;
    virtual bool operator==(const SensorKey& key) const = 0;
    virtual std::unique_ptr<ISensor> clone() const = 0;
};