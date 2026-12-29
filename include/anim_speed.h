#ifndef _ANIM_SPEED_H_
#define _ANIM_SPEED_H_

#include <stdint.h>

// Scales a frame interval by the animation speed setting (1..100).
// 50 = base interval, 1 = about 4x slower, 100 = 4x faster.
inline uint32_t animInterval(uint32_t baseMs, int speed)
{
  if (speed < 1) speed = 1;
  if (speed > 100) speed = 100;
  uint32_t interval = speed <= 50
      ? baseMs * (50 + 3 * (50 - speed)) / 50
      : baseMs * 50 / (50 + 3 * (speed - 50));
  return interval > 0 ? interval : 1;
}

// Counts the animation steps that are due, so short intervals keep their pace
// even when the main loop is slower than the interval.
struct StepTimer
{
  uint32_t last = 0;
  bool started = false;

  void reset() { started = false; }

  uint8_t steps(uint32_t now, uint32_t interval, uint8_t maxSteps)
  {
    if (!started)
    {
      started = true;
      last = now;
      return 1;
    }
    uint32_t due = (now - last) / interval;
    if (due > maxSteps)
    {
      last = now;
      return maxSteps;
    }
    last += due * interval;
    return due;
  }
};

#endif
