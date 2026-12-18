#pragma once
#include<memory>
#include<optional>
#include<string>
#include"SensorKey.hpp"
#include"Device.hpp"

/**
 * @author giam3tta
 * 
 *  @interface
 *  @brief interface for accessing a registry on read with devices and sensors
 *  @details allows to read from a registry without access to modifying methods 
 *  meant to be used with @see IDeviceRegistryWriter in final implementation
 * @attention implementations must be thread safe
 *
 */

class IDeviceRegistryReader{
public:
    virtual ~IDeviceRegistryReader() = default;
    virtual std::size_t deviceCount() const = 0;
    virtual std::size_t sensorCount() const = 0;
    virtual std::optional<std::size_t> sensorCountForDevice(const std::string_view device_id) const = 0;
    virtual std::optional<std::shared_ptr<const Device>> findDeviceById(const std::string_view device_id) const = 0;
    virtual std::optional<std::shared_ptr<const ISensor>> findSensorByKey(const SensorKey& s_key) const = 0;
    virtual bool isDevicePresent(const std::string_view device_key) const = 0;
    virtual bool isSensorPresent(const SensorKey& s_key) const = 0;
    //virtual std::string snapshot() const = 0;
};

/**
 * @author giam3tta
 * 
 *  @interface
 *  @brief interface for accessing a registry on read with devices and sensors
 *  @details allows to write on a registry
 *  meant to be used with @see IDeviceRegistryReader in final implementation
 * @attention implementations must be thread safe
 *
 */
class IDeviceRegistryWriter{
public:
    virtual ~IDeviceRegistryWriter() = default;
    virtual bool insertDevice(const Device& device) = 0;
    virtual SensorDeviceCouplingOutcome coupleSensor(const std::string_view device_id, const ISensor& sensor) = 0;
    virtual bool removeDevice(const std::string_view device_id) = 0;
    virtual bool decoupleSensor(const SensorKey& s_key) = 0;
    virtual void refresh() = 0;
};