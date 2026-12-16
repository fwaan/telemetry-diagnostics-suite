#pragma once
#include<string>
#include<chrono>
#include<optional>

/// @enum 
/// @brief models the possible states of a device 
//Per il futuro giovanni, la prossima volta metti la enum dentro la struct e parti direttamente con la enum
enum class device_status{
    OFFLINE,
    ONLINE,
};
 
inline std::string toString(const device_status& s){
    switch(s){
        case device_status::OFFLINE: return "offline";
        case device_status::ONLINE: return "online";
    }
    return "?";
}

inline constexpr bool toBool(const device_status& s) { return s != device_status::OFFLINE; }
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
 * FIX: changes s from bool to enum, bugs may arise
 */

inline bool operator!(device_status s){ return s == device_status::OFFLINE; }


struct DeviceStatus{
    std::string device_id; ///Id of the device that changed its status
    std::chrono::system_clock::time_point timestamp; ///Timestamp of the event
    device_status s; ///The new status
    //add a vector of sensors to determine the reason of the error ?
};