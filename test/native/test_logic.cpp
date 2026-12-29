#include <cassert>
#include <cstdint>
#include "alarm_schedule.h"
#include "anim_speed.h"
#include "delayed_write.h"
#include "file_paths.h"

static uint32_t at(unsigned hour, unsigned minute)
{
  return (hour * 60 + minute) * 60000UL;
}

int main()
{
  assert(validFilePath("/", true));
  assert(!validFilePath("/"));
  assert(validFilePath("/map/klok bestand.js"));
  assert(validFilePath("/.instellingen"));
  assert(!validFilePath(nullptr));
  assert(!validFilePath("bestand"));
  assert(!validFilePath("/map/"));
  assert(!validFilePath("/map//bestand"));
  assert(!validFilePath("/map/../bestand"));
  assert(!validFilePath("/./bestand"));
  assert(!validFilePath("/map\\bestand"));
  assert(!validFilePath("/bestand\n"));

  DelayedWrite write;
  assert(!write.due(50000, 10000));
  write.schedule(50000);
  assert(!write.due(59999, 10000));
  write.schedule(59999);
  assert(!write.due(60000, 10000));
  assert(write.due(69999, 10000));
  write.cancel();
  assert(!write.due(80000, 10000));
  write.schedule(UINT32_MAX - 4999);
  assert(!write.due(4999, 10000));
  assert(write.due(5000, 10000));

  auto weekendStart = alarmSchedule(AlarmType::weekend, 23, 30, 60, 0, at(23, 30));
  assert(weekendStart.active && weekendStart.progress == 0.0f);
  auto monday = alarmSchedule(AlarmType::weekend, 23, 30, 60, 1, at(0, 0));
  assert(monday.active && monday.progress == 0.5f);
  assert(!alarmSchedule(AlarmType::weekend, 23, 30, 60, 1, at(0, 30)).active);
  assert(!alarmSchedule(AlarmType::weekend, 23, 30, 60, 6, at(0, 10)).active);
  assert(alarmSchedule(AlarmType::workingdays, 23, 30, 60, 6, at(0, 10)).active);
  assert(!alarmSchedule(AlarmType::workingdays, 23, 30, 60, 1, at(0, 10)).active);
  assert(!alarmSchedule(AlarmType::always, 12, 0, 0, 1, at(12, 0)).active);
  assert(alarmSchedule(AlarmType::always, 12, 0, 1, 1, at(12, 0)).active);
  assert(!alarmSchedule(AlarmType::always, 12, 0, 1, 1, at(12, 1)).active);

  bool first = false;
  bool second = false;
  assert(!oneOffAlarmFinished(first, true, true, AlarmType::oneoff));
  assert(!oneOffAlarmFinished(second, true, true, AlarmType::oneoff));
  assert(oneOffAlarmFinished(first, false, true, AlarmType::oneoff));
  assert(second);
  assert(oneOffAlarmFinished(second, false, true, AlarmType::oneoff));
  assert(!oneOffAlarmFinished(first, false, true, AlarmType::oneoff));
  first = true;
  assert(!oneOffAlarmFinished(first, false, false, AlarmType::oneoff));
  assert(!first);

  assert(animInterval(200, 50) == 200);
  assert(animInterval(200, 100) == 50);
  assert(animInterval(100, 1) == 394);
  assert(animInterval(100, 0) == animInterval(100, 1));
  assert(animInterval(2, 100) == 1);

  StepTimer timer;
  assert(timer.steps(UINT32_MAX - 9, 10, 4) == 1);
  assert(timer.steps(UINT32_MAX - 5, 10, 4) == 0);
  assert(timer.steps(15, 10, 4) == 2);
  assert(timer.steps(20, 10, 4) == 1);
  assert(timer.steps(1000, 10, 4) == 4);
  assert(timer.steps(1009, 10, 4) == 0);
}
