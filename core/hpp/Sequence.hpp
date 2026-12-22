#pragma once
#include<cstdint>

/**
 * @author giam3tta
 * @brief represents a linear sequence of integers ids for a sensor
 * 
 * OVERFLOW: expected and managed
*/
class Sequence{
    std::uint64_t curr = 0;

public:

    Sequence() : curr(0){}
    Sequence(const std::uint64_t starts_at) : curr(starts_at) {}

    inline std::uint64_t getCurr() const { return curr; }
    inline std::uint64_t next() const { return curr+1; }
    
    inline std::uint64_t operator++(){ return ++curr; }

    inline void reset() { curr = 0; }
};