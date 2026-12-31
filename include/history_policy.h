#pragma once

// Pure history rules: no Arduino dependency, so they can be tested on a computer.

#include <algorithm>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

namespace history
{
static constexpr int64_t SECONDS_PER_DAY = 86400;

// Days since 1970-01-01, in UTC.
inline long dayOf(int64_t timestamp)
{
    return (long)(timestamp / SECONDS_PER_DAY);
}

// A day expires only when even its last second is out of the retention window.
inline bool isExpired(long day, int64_t now, int retentionDays)
{
    return ((int64_t)day + 1) * SECONDS_PER_DAY <=
           now - retentionDays * SECONDS_PER_DAY;
}

// Accepts "20454.csv", with or without a leading directory.
inline bool parseDayFile(const char *name, long &day)
{
    const char *slash = strrchr(name, '/');
    const char *base = slash ? slash + 1 : name;

    if (*base < '0' || *base > '9')
    {
        return false;
    }

    char *end = nullptr;
    const long value = strtol(base, &end, 10);

    if (strcmp(end, ".csv") != 0)
    {
        return false;
    }

    day = value;
    return true;
}

inline void formatDayPath(const char *dir, long day, char *out, size_t size)
{
    snprintf(out, size, "%s/%ld.csv", dir, day);
}

// Sorted list of the days that have a file, kept in RAM to avoid
// scanning the directory on every write.
class DayIndex
{
public:
    void clear() { days_.clear(); }

    void add(long day)
    {
        const auto it = std::lower_bound(days_.begin(), days_.end(), day);

        if (it == days_.end() || *it != day)
        {
            days_.insert(it, day);
        }
    }

    void remove(long day)
    {
        const auto it = std::lower_bound(days_.begin(), days_.end(), day);

        if (it != days_.end() && *it == day)
        {
            days_.erase(it);
        }
    }

    bool oldestExpired(int64_t now, int retentionDays, long &day) const
    {
        if (days_.empty() || !isExpired(days_.front(), now, retentionDays))
        {
            return false;
        }

        day = days_.front();
        return true;
    }

    const std::vector<long> &all() const { return days_; }

private:
    std::vector<long> days_;
};
}
