// ESP8266 Wordclock
// Copyright (C) 2016 Thoralt Franz, https://github.com/thoralt
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

#ifndef _NTP_H_
#define _NTP_H_

#include <Arduino.h>
#include <IPAddress.h>

typedef void (*TNtpCallback)(uint8_t, uint8_t, uint8_t, uint8_t, uint16_t);

class NtpClass
{
public:
	void begin(IPAddress ip, TNtpCallback callback, int timezone, bool DST);
	void setServer(IPAddress address);
	void setTimeZone(int timeZone);
	void process();
	bool incrementMinute();
	bool incrementHour();

	int h = 0;
	int m = 0;
	int s = 0;
	int year = 0;
	int month = 0;
	int day = 0;
	int weekday = 0;
	int yearday = 0;
	int ms = 0;

private:
	void configureTime();
	bool adjustTime(long seconds);

	IPAddress timeServer;
	TNtpCallback callback = nullptr;
	int timeZone = 0;
	bool useDST = false;
	bool syncPending = false;
};

extern NtpClass NTP;

#endif
