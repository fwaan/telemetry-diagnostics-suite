#pragma once
#include<string>
#include<vector>
#include<optional>
#include<memory>
#include<cstdint>
#include<algorithm>
#include"SensorKey.hpp"
#include"Sensor.hpp"
#include"ISensor.hpp"

/**
 * @enum
 * @brief represents the possible values when coupling a device and a sensor
 */
enum class SensorDeviceCouplingOutcome{
    OK, ///Sensor and device are coupled
    INVALID_DEVICE_ID, ///Mismatch between device id and sensor's device id
    ALREADY_COUPLED, ///The sensor's id is already in use in the device
    DEVICE_NOT_PRESENT //When the device that is triyng to be coupled is not present in the registry
};

/**
 * @class 
 * @author giam3tta, fwaan
 * 
 * @brief data model for a device
 * @warning responsibility of coherence between device id and sensor key is responsibility of the creator
 *  also responsibility for max lenght of description
 */

class Device{
    std::string device_id;
    std::string name;
    std::vector<std::unique_ptr<ISensor>> sensors;
    std::string description;
    std::string revision;

public:
    Device(std::string device_id, std::vector<std::unique_ptr<ISensor>> sensors, std::string description, std::string revision)
        : device_id(std::move(device_id)), sensors(std::move(sensors)), description(std::move(description)), revision(std::move(revision)) {}

    static constexpr std::uint16_t DESCRIPTION_MAX_SIZE = 512;

    inline const std::string& getId() const { return device_id; }
    inline const std::vector<std::unique_ptr<ISensor>>& getSensors() const { return sensors; }
    inline const std::string& getDescription() const { return description; }
    inline const std::string& getRevision() const { return revision; }
    inline const std::string& getName() const { return name; }

    /// @brief checks if the given sensor is part of the device using its key
    /// @param s_key key of the sensor to search
    /// @returns true if part of the device, false if not found
    inline bool isPartOf(const SensorKey& s_key) const {
        return (std::find_if(sensors.begin(), sensors.end(), [s_key](const auto& ptr) { return *ptr == s_key;}) != sensors.end());
    }

    /// @brief allows to couple a new sensor to the device
    /// @details checks if the sensor is properly configured (matching between ids) and is not already present, if everything is correct, they are coupled otherwise
    /// returns the appropriate code
    /// @param sensor sensor to be added
    /// @returns code of completition of the procedure @see SensorDeviceCoupelingOutcome
    SensorDeviceCouplingOutcome addSensor(const ISensor& sensor);

    /// @brief decouples and destroys a sensor
    /// @param s_key key of the sensor to be destroyed
    /// @warning If found the sensor is destroyed
    /// @returns true if the sensor was found and destroyed, false otherwise 
    bool removeSensor(const SensorKey& s_key);

    /// @brief searches for a sensor in the device using its key, and if its found, returns a reference to it
    /// @param s_key key of the sensor to look for
    /// @returns a reference to the sensor if found, std::nullopt if not present
    std::optional<std::reference_wrapper<const ISensor>> getSensor(const SensorKey& s_key);

    /// @brief returns the number of sensors coupled to the device
    /// @return number of sensors
    inline std::size_t count() const { return sensors.size(); }

};