#pragma once
#include<string>
#include<chrono>

using status = bool;
#define ONLINE true
#define OFFLINE false

/**
 * @author giam3tta
 * 
 * @struct
 * @brief result of computation for retained payload values
 * 
 * @concept Visitor
 * @details variant of @see Sample specific per retained values comunication. In this context the default assumed usage for retained value is to
 * check the online status of the specified #DEVICE, thus the defines above. Statuses are coupled with devices
 * 
 */

struct DeviceStatus{
    std::string device_id; ///Id of the device that changed its status
    std::chrono::system_clock::time_point timestamp; ///Timestamp of the event
    status s; ///The new status
    //add a vector of sensors to determine the reason of the error ?
};