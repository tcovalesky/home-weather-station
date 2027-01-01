#include <unity.h>

#include "clock_policy.h"

using namespace clock_policy;

static constexpr uint32_t MINUTE = 60000;

void setUp() {}
void tearDown() {}

// CA1 and CA2
void test_requests_as_soon_as_connected()
{
    SyncRequester sync(MINUTE);
    TEST_ASSERT_FALSE(sync.shouldRequest(1000, false, false));
    TEST_ASSERT_TRUE(sync.shouldRequest(3000, true, false));
    TEST_ASSERT_FALSE(sync.shouldRequest(3001, true, false));
}

// CA4 and CA5: Wi-Fi is up, but there is no internet
void test_retries_every_minute_until_confirmed()
{
    SyncRequester sync(MINUTE);
    TEST_ASSERT_TRUE(sync.shouldRequest(3000, true, false));
    TEST_ASSERT_FALSE(sync.shouldRequest(3000 + MINUTE - 1, true, false));
    TEST_ASSERT_TRUE(sync.shouldRequest(3000 + MINUTE, true, false));
    TEST_ASSERT_FALSE(sync.shouldRequest(3000 + 5 * MINUTE, true, true));
}

void test_requests_again_after_reconnecting()
{
    SyncRequester sync(MINUTE);
    TEST_ASSERT_TRUE(sync.shouldRequest(3000, true, false));
    TEST_ASSERT_FALSE(sync.shouldRequest(4000, false, false));
    TEST_ASSERT_TRUE(sync.shouldRequest(5000, true, false));
}

// CA1 and CA2
void test_records_at_once_when_confirmed()
{
    RecordSchedule schedule(MINUTE, MINUTE);
    TEST_ASSERT_FALSE(schedule.shouldRecord(3000, true, false));
    TEST_ASSERT_TRUE(schedule.shouldRecord(5000, true, true));
    TEST_ASSERT_FALSE(schedule.shouldRecord(5000 + MINUTE - 1, true, true));
    TEST_ASSERT_TRUE(schedule.shouldRecord(5000 + MINUTE, true, true));
}

// CA4
void test_uses_old_time_after_grace_period()
{
    RecordSchedule schedule(MINUTE, MINUTE);
    TEST_ASSERT_FALSE(schedule.shouldRecord(MINUTE - 1, true, false));
    TEST_ASSERT_TRUE(schedule.shouldRecord(MINUTE, true, false));

    // A late confirmation keeps the one-minute interval.
    TEST_ASSERT_FALSE(schedule.shouldRecord(MINUTE + 1000, true, true));
    TEST_ASSERT_TRUE(schedule.shouldRecord(2 * MINUTE, true, true));
}

// CA5
void test_never_records_without_time()
{
    RecordSchedule schedule(MINUTE, MINUTE);
    for (uint32_t now = 0; now < 600 * MINUTE; now += 1000)
    {
        TEST_ASSERT_FALSE(schedule.shouldRecord(now, false, false));
    }
    TEST_ASSERT_TRUE(schedule.shouldRecord(600 * MINUTE, true, true));
}

void test_survives_millis_wrap_around()
{
    const uint32_t before = UINT32_MAX - 9999; // 10 s before the wrap

    RecordSchedule schedule(MINUTE, MINUTE);
    TEST_ASSERT_TRUE(schedule.shouldRecord(before, true, true));
    TEST_ASSERT_FALSE(schedule.shouldRecord(before + MINUTE - 1, true, true));
    TEST_ASSERT_TRUE(schedule.shouldRecord(before + MINUTE, true, true));

    SyncRequester sync(MINUTE);
    TEST_ASSERT_TRUE(sync.shouldRequest(before, true, false));
    TEST_ASSERT_FALSE(sync.shouldRequest(before + MINUTE - 1, true, false));
    TEST_ASSERT_TRUE(sync.shouldRequest(before + MINUTE, true, false));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_requests_as_soon_as_connected);
    RUN_TEST(test_retries_every_minute_until_confirmed);
    RUN_TEST(test_requests_again_after_reconnecting);
    RUN_TEST(test_records_at_once_when_confirmed);
    RUN_TEST(test_uses_old_time_after_grace_period);
    RUN_TEST(test_never_records_without_time);
    RUN_TEST(test_survives_millis_wrap_around);
    return UNITY_END();
}
