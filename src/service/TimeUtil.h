#pragma once
#include <ctime>
#include <string>
using namespace std;

class TimeUtil {
public:
    static long long now() { return static_cast<long long>(time(nullptr)); }

    static string format(long long timestamp) {
        time_t t = static_cast<time_t>(timestamp);
        tm* local = localtime(&t);
        if (local == nullptr) return "unknown";
        char buffer[32];
        strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", local);
        return buffer;
    }
};