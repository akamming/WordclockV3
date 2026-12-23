// ESP8266 Wordclock
// Copyright (C) 2016 Thoralt Franz, https://github.com/thoralt
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

#include "ntp.h"

#include <coredecls.h>
#include <lwip/apps/sntp.h>
#include <sys/time.h>
#include <time.h>

NtpClass NTP;

void NtpClass::begin(IPAddress ip, TNtpCallback callback, int timezone, bool DST)
{
	this->timeServer = ip;
	this->callback = callback;
	this->timeZone = timezone;
	this->useDST = DST;
	settimeofday_cb([this](bool fromSntp) {
		if (fromSntp) this->syncPending = true;
	});
	sntp_servermode_dhcp(0);
	configureTime();
}

void NtpClass::configureTime()
{
	char tz[48];
	if (useDST)
		snprintf(tz, sizeof(tz), "STD%+dDST,M3.5.0/2,M10.5.0/3", -timeZone);
	else
		snprintf(tz, sizeof(tz), "STD%+d", -timeZone);

	// The String overload keeps the server address alive for the SNTP client.
	configTime(tz, timeServer.toString());
}

void NtpClass::setServer(IPAddress address)
{
	timeServer = address;
	configureTime();
}

void NtpClass::setTimeZone(int timezone)
{
	timeZone = timezone;
	configureTime();
}

void NtpClass::process()
{
	struct timeval now;
	struct tm local;
	if (gettimeofday(&now, nullptr) != 0 || localtime_r(&now.tv_sec, &local) == nullptr)
	{
		Serial.println(F("NTP: failed to read local time"));
		return;
	}

	h = local.tm_hour;
	m = local.tm_min;
	s = local.tm_sec;
	year = local.tm_year + 1900;
	month = local.tm_mon + 1;
	day = local.tm_mday;
	weekday = local.tm_wday;
	yearday = local.tm_yday;
	ms = now.tv_usec / 1000;

	if (syncPending)
	{
		syncPending = false;
		randomSeed(now.tv_sec);
		Serial.printf("NTP: synchronized local time %04d-%02d-%02d %02d:%02d:%02d\n",
			year, month, day, h, m, s);
		if (callback) callback(weekday, h, m, s, ms);
	}
}

bool NtpClass::adjustTime(long seconds)
{
	struct timeval now;
	if (gettimeofday(&now, nullptr) != 0)
	{
		Serial.println(F("NTP: failed to read time for adjustment"));
		return false;
	}
	now.tv_sec += seconds;
	if (settimeofday(&now, nullptr) != 0)
	{
		Serial.println(F("NTP: failed to adjust time"));
		return false;
	}
	process();
	return true;
}

bool NtpClass::incrementMinute()
{
	return adjustTime(m == 59 ? -59L * 60 : 60);
}

bool NtpClass::incrementHour()
{
	return adjustTime(h == 23 ? -23L * 3600 : 3600);
}
