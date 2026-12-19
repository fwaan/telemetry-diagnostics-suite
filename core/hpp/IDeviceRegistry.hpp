#pragma once
#include<memory>
#include<optional>
#include<string>
#include<vector>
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

    /// @brief counts all the devices in the registry
    /// @return the number of devices in the registry
    virtual std::size_t deviceCount() const = 0;

    /// @brief counts all sensors in the registry
    /// @return the number of sensors in the registry
    virtual std::size_t sensorCount() const = 0;

    /// @brief checks if the registry is empty
    /// @return true if empty
    virtual bool isEmpty() const = 0;

    /// @brief counts all the sensors for specified device
    /// @param device_id id of the device
    /// @return the number of sensors if the device is registered in the registry otherwise std::nullopt
    virtual std::optional<std::size_t> sensorCountForDevice(const std::string_view device_id) const = 0;

    /// @brief looks for the device in the registry
    /// @param device_id id of the device
    /// @return shared pointer to the device if present otherwise nullptr
    virtual std::shared_ptr<const Device> findDeviceById(const std::string_view device_id) const = 0;

    /// @brief looks for sensor in the registry by key @see SensorKey
    /// @param s_key the key of the sensor
    /// @return shared pointer to the sensor if found otherwise nullptr
    virtual std::shared_ptr<const ISensor> findSensorByKey(const SensorKey& s_key) const = 0;

    /// @return all the devices in the registry if not empty 
    virtual std::optional<std::vector<std::shared_ptr<const Device>>> findAll() const = 0;

    /// @brief looks for the device in the registry using its id
    /// @param device_key the id of the device
    /// @return true if found otherwise false
    virtual bool isDevicePresent(const std::string_view device_key) const = 0;

    /// @brief looks for the sensor in the registry using its key @see SensorKey
    /// @param s_key the key of the sensor
    /// @return true if found otherwise false
    virtual bool isSensorPresent(const SensorKey& s_key) const = 0;
    //virtual std::string snapshot() const = 0;
};

/**
 * @author giam3tta
 * 
 *  @interface
 *  @brief interface for accessing a registry on write with devices and sensors
 *  @details allows to write on a registry
 *  meant to be used with @see IDeviceRegistryReader in final implementation
 * @attention implementations must be thread safe
 *
 */
class IDeviceRegistryWriter{
public:
    virtual ~IDeviceRegistryWriter() = default;
    /// @brief tries to add the device into the registry
    /// @param device the device to be inserted
    /// @return true if insertion was valid, false if the device was already in the registry
    virtual bool insertDevice(const Device& device) = 0;
    /// @brief registers a sensor within a device while checking for coherence conditions @see SensorDeviceCouplingOutcome 
    /// @param device_id the id of the device
    /// @param sensor the sensor to be coupled
    /// @return code of execution @see SensorDeviceCouplingOutcome
    virtual SensorDeviceCouplingOutcome coupleSensor(const std::string_view device_id, const ISensor& sensor) = 0;
    /// @brief tries to remove the device from the registry
    /// @param device_id the id of the device
    /// @return true if the device was found and removed otherwise false
    virtual bool removeDevice(const std::string_view device_id) = 0;
    /// @brief tries to decouple a sensor from a device
    /// @param s_key the key of the sensor
    /// @return true if the sensor was found and removed otherwise false
    virtual bool decoupleSensor(const SensorKey& s_key) = 0;
    /// @brief synchronizes the registry with the db @see DeviceRepository
    virtual void refresh() = 0;
};