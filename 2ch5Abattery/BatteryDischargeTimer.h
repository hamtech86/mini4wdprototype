#pragma once

// Hardware-independent state transitions for the Battery discharge clock.
// Keep this header C++11-compatible for the Arduino AVR toolchain.
namespace battery_timer {

inline unsigned long elapsed(
    bool running,
    unsigned long start_time,
    unsigned long frozen_elapsed_ms,
    unsigned long now_ms)
{
    // Unsigned subtraction intentionally handles millis() rollover.
    return running ? now_ms - start_time : frozen_elapsed_ms;
}

inline void start(
    bool &running,
    int &stop_reason,
    unsigned long &start_time,
    unsigned long &frozen_elapsed_ms,
    unsigned long now_ms)
{
    running = true;
    stop_reason = 0;
    start_time = now_ms;
    frozen_elapsed_ms = 0;
}

inline void finish(
    bool &running,
    int &stop_reason,
    unsigned long &frozen_elapsed_ms,
    unsigned long elapsed_ms,
    int terminal_reason)
{
    // Apply the first terminal event only; repeated STOP cannot overwrite it.
    if (!running)
        return;

    frozen_elapsed_ms = elapsed_ms;
    running = false;
    stop_reason = terminal_reason;
}

inline void stop(
    bool &running,
    int &stop_reason,
    unsigned long start_time,
    unsigned long &frozen_elapsed_ms,
    unsigned long now_ms)
{
    finish(running, stop_reason, frozen_elapsed_ms,
           now_ms - start_time, 3); // Manual STOP
}

} // namespace battery_timer
