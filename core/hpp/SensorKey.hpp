#pragma once
#include<string>

/**
 * @author giam3tta
 * 
 * @struct 
 * @brief represents the "primary key" of a given sensor
 * 
 * @details it is the pair sensor_key and the device_key, unique indentifier of the device of which the sensor is part of
 * 
 */

struct SensorKey{
    std::string device_id; ///Id of the device
    std::string sensor_id; ///Id of the sensor
};