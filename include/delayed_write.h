#ifndef DELAYED_WRITE_H
#define DELAYED_WRITE_H

#include <stdint.h>

class DelayedWrite
{
public:
  void schedule(uint32_t now) { lastChange = now; pending = true; }
  void cancel() { pending = false; }
  bool due(uint32_t now, uint32_t timeout) const
  {
    return pending && static_cast<uint32_t>(now - lastChange) >= timeout;
  }

private:
  uint32_t lastChange = 0;
  bool pending = false;
};

#endif
