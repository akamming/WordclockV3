// ESP8266 Wordclock
// Copyright (C) 2016 Thoralt Franz, https://github.com/thoralt
//
//  See particle.cpp for description.
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
#ifndef PARTICLE_H_
#define PARTICLE_H_

#include <vector>
#include <algorithm>
#include "config.h"

#define MAX_PARTICLE_DISTANCE 8

// Kept small and without vtable: the explosion effect holds hundreds of these.
class Particle
{
private:
	static const float ParticleGradient[MAX_PARTICLE_DISTANCE];
	float x, y, vx, vy;
	uint8_t x0, y0;
	uint16_t delay;

public:
	float move();

	Particle(uint8_t x, uint8_t y, float vx, float vy, uint16_t delay);

	void render(uint8_t *target, palette_entry palette[]);
	bool alive() const { return distance() <= MAX_PARTICLE_DISTANCE; }
	float distance() const;
	float distanceTo(float x, float y) const;
};

#endif /* PARTICLE_H_ */
