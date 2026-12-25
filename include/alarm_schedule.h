#ifndef ALARM_SCHEDULE_H
#define ALARM_SCHEDULE_H

#include <stdint.h>

enum class AlarmType
{
  oneoff, always, weekend, workingdays
};

struct AlarmScheduleResult
{
  bool active;
  float progress;
};

inline AlarmScheduleResult alarmSchedule(AlarmType type, uint8_t hour, uint8_t minute,
                                         uint8_t duration, uint8_t weekday, uint32_t now)
{
  constexpr uint32_t dayMillis = 24UL * 60 * 60 * 1000;
  if (hour >= 24 || minute >= 60 || weekday >= 7 || now >= dayMillis || duration == 0)
    return {false, 0.0f};

  const uint32_t start = (static_cast<uint32_t>(hour) * 60 + minute) * 60000UL;
  const uint32_t elapsed = now >= start ? now - start : now + dayMillis - start;
  const uint32_t durationMillis = static_cast<uint32_t>(duration) * 60000UL;
  if (elapsed >= durationMillis) return {false, 0.0f};

  const uint8_t startDay = now >= start ? weekday : (weekday + 6) % 7;
  const bool matchesDay = type == AlarmType::oneoff || type == AlarmType::always ||
    (type == AlarmType::weekend && (startDay == 0 || startDay == 6)) ||
    (type == AlarmType::workingdays && startDay >= 1 && startDay <= 5);
  return {matchesDay, matchesDay ? static_cast<float>(elapsed) / durationMillis : 0.0f};
}

inline bool oneOffAlarmFinished(bool &wasActive, bool active, bool enabled, AlarmType type)
{
  const bool finished = wasActive && !active && enabled && type == AlarmType::oneoff;
  wasActive = active;
  return finished;
}

#endif
