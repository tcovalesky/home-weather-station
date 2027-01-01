#pragma once

// Pure clock rules: no Arduino dependency, so they can be tested on a computer.
// All times are millis() values, compared by difference to survive wrap-around.

#include <stdint.h>

namespace clock_policy
{
// Decides when to ask the internet for the time.
class SyncRequester
{
public:
    explicit SyncRequester(uint32_t retryMs) : retryMs_(retryMs) {}

    bool shouldRequest(uint32_t now, bool connected, bool confirmed)
    {
        if (!connected)
        {
            requested_ = false; // Ask right away on the next connection.
            return false;
        }

        if (confirmed || (requested_ && now - lastRequest_ < retryMs_))
        {
            return false;
        }

        requested_ = true;
        lastRequest_ = now;
        return true;
    }

private:
    uint32_t retryMs_;
    uint32_t lastRequest_ = 0;
    bool requested_ = false;
};

// Decides when to record: at once when the time is confirmed, or after a
// grace period when only an old, unconfirmed time is available.
class RecordSchedule
{
public:
    RecordSchedule(uint32_t intervalMs, uint32_t graceMs)
        : intervalMs_(intervalMs), graceMs_(graceMs) {}

    bool shouldRecord(uint32_t now, bool hasTime, bool confirmed)
    {
        if (!started_)
        {
            // millis() starts at zero on boot, so "now" is the uptime.
            if (!hasTime || (!confirmed && now < graceMs_))
            {
                return false;
            }

            started_ = true;
        }
        else if (now - lastRecord_ < intervalMs_)
        {
            return false;
        }

        lastRecord_ = now;
        return true;
    }

private:
    uint32_t intervalMs_;
    uint32_t graceMs_;
    uint32_t lastRecord_ = 0;
    bool started_ = false;
};
}
