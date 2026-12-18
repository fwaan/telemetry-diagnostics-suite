#pragma once
#include"SensorKey.hpp"


/**
 * @author giam3tta
 * 
 *  @interface
 *  @brief interface for accessing a registry with devices and sensors
 *  
 */

class IDeviceRegistry{
public:
    virtual ~IDeviceRegistry() = 0;
    virtual std::uint32_t deviceCount() const = 0;
    virtual std::uint32_t sensorCount() const = 0;
};