#include "../2ch5Abattery/BatteryDischargeTimer.h"

#include <cassert>
#include <climits>
#include <iostream>

struct ChannelClock {
    bool running = false;
    int stop_reason = 0;
    unsigned long start_time = 0;
    unsigned long elapsed_ms = 0;
};

static unsigned long read(const ChannelClock &ch, unsigned long now) {
    return battery_timer::elapsed(
        ch.running, ch.start_time, ch.elapsed_ms, now);
}

static void test_manual_stop_freezes_and_is_idempotent() {
    ChannelClock ch;
    battery_timer::start(ch.running, ch.stop_reason, ch.start_time, ch.elapsed_ms, 1000UL);
    assert(read(ch, 4750UL) == 3750UL);

    battery_timer::stop(ch.running, ch.stop_reason, ch.start_time, ch.elapsed_ms, 5000UL);
    assert(!ch.running);
    assert(ch.stop_reason == 3);
    assert(ch.elapsed_ms == 4000UL);
    assert(read(ch, 9000UL) == 4000UL);

    battery_timer::stop(ch.running, ch.stop_reason, ch.start_time, ch.elapsed_ms, 12000UL);
    assert(ch.stop_reason == 3);
    assert(ch.elapsed_ms == 4000UL);
    assert(read(ch, 15000UL) == 4000UL);
}

static void test_complete_and_timeout_survive_repeated_stop() {
    ChannelClock complete;
    battery_timer::start(complete.running, complete.stop_reason, complete.start_time, complete.elapsed_ms, 200UL);
    battery_timer::finish(complete.running, complete.stop_reason, complete.elapsed_ms, 8800UL, 1);
    assert(!complete.running && complete.stop_reason == 1 && complete.elapsed_ms == 8800UL);
    battery_timer::stop(complete.running, complete.stop_reason, complete.start_time, complete.elapsed_ms, 30000UL);
    assert(complete.stop_reason == 1 && complete.elapsed_ms == 8800UL);

    ChannelClock timeout;
    battery_timer::start(timeout.running, timeout.stop_reason, timeout.start_time, timeout.elapsed_ms, 500UL);
    battery_timer::finish(timeout.running, timeout.stop_reason, timeout.elapsed_ms, 3600000UL, 2);
    battery_timer::stop(timeout.running, timeout.stop_reason, timeout.start_time, timeout.elapsed_ms, 4000000UL);
    assert(!timeout.running && timeout.stop_reason == 2 && timeout.elapsed_ms == 3600000UL);
}

static void test_start_resets_clock_and_reason() {
    ChannelClock ch;
    battery_timer::start(ch.running, ch.stop_reason, ch.start_time, ch.elapsed_ms, 10UL);
    battery_timer::stop(ch.running, ch.stop_reason, ch.start_time, ch.elapsed_ms, 110UL);
    battery_timer::start(ch.running, ch.stop_reason, ch.start_time, ch.elapsed_ms, 9000UL);
    assert(ch.running);
    assert(ch.stop_reason == 0);
    assert(ch.elapsed_ms == 0UL);
    assert(read(ch, 9125UL) == 125UL);
}

static void test_channels_are_independent() {
    ChannelClock ch1, ch2;
    battery_timer::start(ch1.running, ch1.stop_reason, ch1.start_time, ch1.elapsed_ms, 100UL);
    battery_timer::start(ch2.running, ch2.stop_reason, ch2.start_time, ch2.elapsed_ms, 500UL);
    battery_timer::stop(ch1.running, ch1.stop_reason, ch1.start_time, ch1.elapsed_ms, 1100UL);
    assert(read(ch1, 5000UL) == 1000UL);
    assert(read(ch2, 1500UL) == 1000UL);
    assert(ch2.running);
    battery_timer::stop(ch2.running, ch2.stop_reason, ch2.start_time, ch2.elapsed_ms, 2500UL);
    assert(read(ch2, 9000UL) == 2000UL);
}

static void test_millis_rollover_uses_unsigned_elapsed() {
    ChannelClock ch;
    const unsigned long start = ULONG_MAX - 49UL;
    battery_timer::start(ch.running, ch.stop_reason, ch.start_time, ch.elapsed_ms, start);
    assert(read(ch, 25UL) == 75UL);
    battery_timer::stop(ch.running, ch.stop_reason, ch.start_time, ch.elapsed_ms, 50UL);
    assert(ch.elapsed_ms == 100UL);
}

int main() {
    test_manual_stop_freezes_and_is_idempotent();
    test_complete_and_timeout_survive_repeated_stop();
    test_start_resets_clock_and_reason();
    test_channels_are_independent();
    test_millis_rollover_uses_unsigned_elapsed();
    std::cout << "Battery discharge timer tests: 5 passed\n";
    return 0;
}
