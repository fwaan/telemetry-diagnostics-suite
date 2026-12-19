#pragma once
#include<unordered_map>
#include<memory>
#include<cstdint>
#include<string>
#include<array>
#include"SensorKey.hpp"

constexpr std::uint8_t PACKET_CATEGORIES = 5;

/**
 * @enum
 * @brief represents the type of packets for @see INetworkStat
 */
enum class PacketType{
    VALID, ///valid packet
    INVALID, ///packet with invalid message
    REPEATED, ///duplicated packet
    MISSING, ///packet missing after time out
    LATE ///packet arrived late
};

using SensorStatVector = std::array<std::uint64_t, 4>;

/**
 * @author giam3tta
 * @struct
 * @brief encapsulates the data red from a NetworkStat object for the whole system
 * @see NetworkStat
 */
struct StatSnapshot{
    /// @brief a map that connects each sensor id with its set of loss packages devided by category
    /// @see DiscardedMessagesType
    std::unordered_map<std::string, SensorStatVector> sensors_matrix;
    /// @brief a map that connects each device with the uncategorized lost packages, fallback for when the message's sending sensor cannot be reconstructed
    std::unordered_map<std::string, std::uint64_t> uncategorized;
};

/**
 * @author giam3tta
 * @struct
 * @brief encapsulates the data red from a NetworkStat object for a specific device
 * @see NetworkStat
 */
struct DeviceStatSnapshot{
    /// @brief The device's id
    std::string device_id;
    /// @brief a map that connects each of the device's sensors with its set of loss packages devided by category
    /// @see DiscardedMessagesType
    std::unordered_map<std::string, SensorStatVector> sensor_matrix;
    /// @brief the number of uncategorized messages for the device
    std::uint64_t uncategorized;
};
