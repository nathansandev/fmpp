#ifndef FMPP_TIME_HPP
#define FMPP_TIME_HPP

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

inline std::string formatUtcTimestamp(std::chrono::system_clock::time_point timestamp) {
    const std::time_t value = std::chrono::system_clock::to_time_t(timestamp);
    std::tm utcTime{};
    if (!gmtime_r(&value, &utcTime)) throw std::runtime_error("Could not format UTC timestamp");
    std::ostringstream formatted;
    formatted << std::put_time(&utcTime, "%Y-%m-%dT%H:%M:%SZ");
    return formatted.str();
}

inline std::string currentUtcTimestamp() {
    return formatUtcTimestamp(std::chrono::system_clock::now());
}

#endif // FMPP_TIME_HPP
