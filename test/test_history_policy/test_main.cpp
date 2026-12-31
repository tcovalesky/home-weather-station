#include <unity.h>

#include <map>

#include "history_policy.h"

using namespace history;

static constexpr int RETENTION = 90;
static constexpr int64_t DAY = SECONDS_PER_DAY;
static constexpr int64_t START = 1767225600; // 2026-01-01T00:00:00Z

// Same partition size as partitions.csv, allocated in 4 KB blocks.
static constexpr long PARTITION_BYTES = 0x9F0000;
static constexpr long BLOCK_BYTES = 4096;
static constexpr long RECORD_BYTES = 26; // "1767225600,1013.25,-10.25\n"

void setUp() {}
void tearDown() {}

void test_day_changes_at_utc_midnight()
{
    TEST_ASSERT_EQUAL(dayOf(START), dayOf(START + DAY - 1));
    TEST_ASSERT_EQUAL(dayOf(START) + 1, dayOf(START + DAY));
}

void test_day_expires_only_after_its_last_second()
{
    const long day = dayOf(START);
    const int64_t limit = START + DAY + RETENTION * DAY;

    TEST_ASSERT_FALSE(isExpired(day, limit - 1, RETENTION));
    TEST_ASSERT_TRUE(isExpired(day, limit, RETENTION));
}

void test_file_name_round_trip()
{
    char path[32];
    long day = 0;

    formatDayPath("/history", 20454, path, sizeof(path));
    TEST_ASSERT_EQUAL_STRING("/history/20454.csv", path);
    TEST_ASSERT_TRUE(parseDayFile(path, day));
    TEST_ASSERT_EQUAL(20454, day);
    TEST_ASSERT_TRUE(parseDayFile("20455.csv", day));
    TEST_ASSERT_EQUAL(20455, day);
}

void test_unrelated_files_are_rejected()
{
    long day = 0;

    TEST_ASSERT_FALSE(parseDayFile("index.html", day));
    TEST_ASSERT_FALSE(parseDayFile(".csv", day));
    TEST_ASSERT_FALSE(parseDayFile("20454.csv.tmp", day));
    TEST_ASSERT_FALSE(parseDayFile("20454", day));
    TEST_ASSERT_FALSE(parseDayFile("-1.csv", day));
}

void test_index_is_sorted_and_unique()
{
    DayIndex index;
    index.add(3);
    index.add(1);
    index.add(2);
    index.add(3);
    index.remove(9);

    TEST_ASSERT_EQUAL(3, index.all().size());
    TEST_ASSERT_EQUAL(1, index.all()[0]);
    TEST_ASSERT_EQUAL(3, index.all()[2]);
}

// Mirrors the firmware: write one record, then remove at most one expired day.
struct Simulation
{
    DayIndex index;
    std::map<long, long> records;

    void tick(int64_t now)
    {
        const long today = dayOf(now);
        index.add(today);
        records[today]++;

        long expired = 0;
        if (index.oldestExpired(now, RETENTION, expired))
        {
            records.erase(expired);
            index.remove(expired);
        }
    }

    long usedBytes() const
    {
        long total = 0;
        for (const auto &entry : records)
        {
            const long bytes = entry.second * RECORD_BYTES;
            total += (bytes + BLOCK_BYTES - 1) / BLOCK_BYTES * BLOCK_BYTES;
        }
        return total;
    }
};

// CA1, CA2 and CA3
void test_450_days_of_continuous_use()
{
    Simulation sim;
    long maxUsed = 0;

    for (int64_t now = START; now < START + 450 * DAY; now += 60)
    {
        sim.tick(now);

        const int64_t oldest = sim.index.all().front() * DAY;
        TEST_ASSERT_TRUE(now - oldest <= 92 * DAY);

        const int64_t windowStart = std::max(START, now - RETENTION * DAY);
        TEST_ASSERT_TRUE(oldest <= windowStart);

        if (now % 3600 == 0)
        {
            maxUsed = std::max(maxUsed, sim.usedBytes());
        }
    }

    // Every retained past day is complete.
    const long today = sim.index.all().back();
    for (const auto &entry : sim.records)
    {
        if (entry.first != today)
        {
            TEST_ASSERT_EQUAL(1440, entry.second);
        }
    }

    TEST_ASSERT_EQUAL(sim.index.all().size(), sim.records.size());
    TEST_ASSERT_LESS_OR_EQUAL(PARTITION_BYTES / 2, maxUsed);
}

// CA2 and the "powered off for a long time" case
void test_catches_up_after_long_power_off()
{
    Simulation sim;
    for (int64_t now = START; now < START + 90 * DAY; now += 60)
    {
        sim.tick(now);
    }

    const int64_t back = START + 300 * DAY;
    for (int64_t now = back; now < back + 91 * 60; now += 60)
    {
        sim.tick(now);
    }

    TEST_ASSERT_EQUAL(1, sim.index.all().size());
    TEST_ASSERT_EQUAL(dayOf(back), sim.index.all().front());
    TEST_ASSERT_EQUAL(91, sim.records[dayOf(back)]);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_day_changes_at_utc_midnight);
    RUN_TEST(test_day_expires_only_after_its_last_second);
    RUN_TEST(test_file_name_round_trip);
    RUN_TEST(test_unrelated_files_are_rejected);
    RUN_TEST(test_index_is_sorted_and_unique);
    RUN_TEST(test_450_days_of_continuous_use);
    RUN_TEST(test_catches_up_after_long_power_off);
    return UNITY_END();
}
