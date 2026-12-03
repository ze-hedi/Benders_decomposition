#include "utilities/common/Uuid.h"

#include <cstdint>
#include <random>
#include <sstream>

// 32 random hex digits, with the version and variant bits set
std::string NewUuid()
{
    std::random_device device;
    std::mt19937_64 generator(
      (static_cast<uint64_t>(device()) << 32) | static_cast<uint64_t>(device()));
    uint64_t high = generator();
    uint64_t low = generator();
    high = (high & 0xFFFFFFFFFFFF0FFFULL) | 0x0000000000004000ULL; // version 4
    low = (low & 0x3FFFFFFFFFFFFFFFULL) | 0x8000000000000000ULL;  // variant 10

    std::ostringstream hex;
    hex << std::hex;
    hex.width(16);
    hex.fill('0');
    hex << high;
    hex.width(16);
    hex << low;
    const std::string digits = hex.str();
    return digits.substr(0, 8) + "-" + digits.substr(8, 4) + "-" + digits.substr(12, 4) + "-"
           + digits.substr(16, 4) + "-" + digits.substr(20, 12);
}
