#pragma once
#include <string>
#include <vector>

/**
 * @author fwaan
 * @struct SensorInfo
 * @brief what the GUI needs to know about a sensor (registry data, not the live values)
 * @details independent from the Sensor/ISensor classes of the registry: an adapter converts them
 */
struct SensorInfo {
    std::string sensor_id;
    std::string quantity;     ///e.g. "Temperature" or whatever
    std::string unit;         ///as text, e.g. "°C" or whatever
    double min_limit = 0.0;
    double max_limit = 0.0;
};

/**
 * @struct DeviceInfo
 * @brief what the GUI needs to know about a device
 * @details the serial number shown in the GUI is the device_id
 */
struct DeviceInfo {
    std::string device_id;
    std::string name;
    std::string description;
    std::string revision;
    std::vector<SensorInfo> sensors;
};