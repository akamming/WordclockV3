// ESP8266 Wordclock
//
//  Full screen effects which are drawn in the configured clock colors:
//  ripple, polar lights, DNA spiral and spaceships.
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
#include <Arduino.h>
#include <math.h>

#include "ledfunctions.h"

#define EFFECTINTERVAL 60

static const int W = LEDFunctionsClass::width;
static const int H = LEDFunctionsClass::height;

static bool isBlack(palette_entry c)
{
  return c.r == 0 && c.g == 0 && c.b == 0;
}

static palette_entry mixColor(palette_entry a, palette_entry b, float t)
{
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  return { (uint8_t)(a.r + (int)((b.r - a.r) * t)),
           (uint8_t)(a.g + (int)((b.g - a.g) * t)),
           (uint8_t)(a.b + (int)((b.b - a.b) * t)) };
}

static palette_entry hueColor(uint8_t hue)
{
  uint8_t ramp = (hue % 85) * 3;
  if (hue < 85) return { (uint8_t)(255 - ramp), ramp, 0 };
  if (hue < 170) return { 0, (uint8_t)(255 - ramp), ramp };
  return { ramp, 0, (uint8_t)(255 - ramp) };
}

// oscillates between lo and hi, bpm times per minute
static int beat(float t, float bpm, int lo, int hi, float phase)
{
  float s = (sinf(2.0f * (float)PI * (t * bpm / 60.0f + phase)) + 1.0f) / 2.0f;
  return lo + (int)(s * (hi - lo) + 0.5f);
}

static float lattice(uint32_t i, uint32_t j, uint32_t k)
{
  uint32_t n = i * 374761393UL + j * 668265263UL + k * 1274126177UL;
  n = (n ^ (n >> 13)) * 1103515245UL;
  return ((n ^ (n >> 16)) & 0xFFFF) / 65535.0f;
}

static float smooth(float v) { return v * v * (3 - 2 * v); }

static float valueNoise(float x, float y, float z)
{
  int ix = (int)x, iy = (int)y, iz = (int)z;
  float fx = smooth(x - ix), fy = smooth(y - iy), fz = smooth(z - iz);
  float planes[2];
  for (int k = 0; k < 2; k++)
  {
    float a = lattice(ix, iy, iz + k);
    float b = lattice(ix + 1, iy, iz + k);
    float c = lattice(ix, iy + 1, iz + k);
    float d = lattice(ix + 1, iy + 1, iz + k);
    float top = a + (b - a) * fx;
    float bottom = c + (d - c) * fx;
    planes[k] = top + (bottom - top) * fy;
  }
  return planes[0] + (planes[1] - planes[0]) * fz;
}

//---------------------------------------------------------------------------------------
// renderEffect
//
// Renders one frame of the current effect mode in the configured clock colors
//
// -> --
// <- --
//---------------------------------------------------------------------------------------
void LEDFunctionsClass::renderEffect()
{
  if (this->effectFrame != 0 &&
      (uint32_t)(millis() - this->lastUpdate) < animInterval(EFFECTINTERVAL, Config.animspeed))
    return;
  this->lastUpdate = millis();

  palette_entry palette[3];
  this->buildDefaultPalette(palette);
  palette_entry bg = palette[0];
  palette_entry fg = palette[1];
  palette_entry second = palette[2];
  if (isBlack(fg)) fg = isBlack(second) ? palette_entry{255, 255, 255} : second;

  if (this->effectFrame == 0)
  {
    for (int i = 0; i < W * H; i++) this->effectCanvas[i] = bg;
    for (Ripple &r : this->ripples) r.radius = -1;
    this->rippleWait = 0;
    this->shipHeading = 2;
  }

  // animation time advances per frame, so it follows the speed setting
  float t = this->effectFrame * (EFFECTINTERVAL / 1000.0f);

  switch (this->mode)
  {
  case DisplayMode::ripple:
  case DisplayMode::rippleColor:
    this->drawRipples(bg, fg, this->mode == DisplayMode::rippleColor && !Config.nightmode);
    break;
  case DisplayMode::polarLights:
    this->drawPolarLights(t, bg, fg, isBlack(second) ? mixColor(bg, fg, 0.5f) : second);
    break;
  case DisplayMode::dnaSpiral:
    this->drawDnaSpiral(t, bg, fg, isBlack(second) ? mixColor(bg, fg, 0.4f) : second);
    break;
  case DisplayMode::spaceships:
    this->drawSpaceships(t, bg, fg, isBlack(second) ? mixColor(bg, fg, 0.4f) : second);
    break;
  default:
    break;
  }
  this->effectFrame++;

  // copy to the LED buffer, including the four corner LEDs
  for (int i = 0; i < NUM_PIXELS; i++)
  {
    palette_entry color = i < W * H ? this->effectCanvas[i] : bg;
    uint32_t offset = LEDFunctionsClass::mapping[i] * 3;
    uint32_t curve = LEDFunctionsClass::brightnessCurveSelect[i] << 8;
    this->currentValues[offset + 0] = brightnessCurvesR[curve + color.r];
    this->currentValues[offset + 1] = brightnessCurvesG[curve + color.g];
    this->currentValues[offset + 2] = brightnessCurvesB[curve + color.b];
  }
}

void LEDFunctionsClass::drawRipples(palette_entry bg, palette_entry fg, bool randomColors)
{
  if (this->rippleWait > 0) this->rippleWait--;
  if (this->rippleWait == 0)
  {
    for (Ripple &r : this->ripples)
    {
      if (r.radius >= 0) continue;
      r.x = random(W);
      r.y = random(H);
      r.radius = 0;
      r.hue = random(256);
      this->rippleWait = random(8, 19);
      break;
    }
  }

  for (int i = 0; i < W * H; i++) this->effectCanvas[i] = bg;

  for (Ripple &r : this->ripples)
  {
    if (r.radius < 0) continue;
    palette_entry color = randomColors ? hueColor(r.hue) : fg;
    float strength = 1.4f * (1 - r.radius / 9);
    if (strength > 1) strength = 1;
    for (int y = 0; y < H; y++)
    {
      for (int x = 0; x < W; x++)
      {
        float dx = x - r.x, dy = y - r.y;
        float edge = 1 - fabsf(sqrtf(dx * dx + dy * dy) - r.radius);
        if (edge > 0)
          this->effectCanvas[x + y * W] = mixColor(this->effectCanvas[x + y * W], color, edge * strength);
      }
    }
    r.radius += 0.28f;
    if (r.radius >= 9) r.radius = -1;
  }
}

void LEDFunctionsClass::drawPolarLights(float t, palette_entry bg, palette_entry fg, palette_entry second)
{
  for (int y = 0; y < H; y++)
  {
    for (int x = 0; x < W; x++)
    {
      float level = (valueNoise(x * 0.55f, y * 0.22f, t * 1.1f) - 0.5f) * 1.7f
                    + 0.80f - fabsf(4.5f - y) * 0.17f;
      if (level < 0) level = 0;
      if (level > 1) level = 1;
      this->effectCanvas[x + y * W] = level < 0.6f
          ? mixColor(bg, second, level / 0.6f)
          : mixColor(second, fg, (level - 0.6f) / 0.4f);
    }
  }
}

void LEDFunctionsClass::drawDnaSpiral(float t, palette_entry bg, palette_entry fg, palette_entry second)
{
  for (int i = 0; i < W * H; i++) this->effectCanvas[i] = mixColor(bg, this->effectCanvas[i], 0.4f);

  for (int y = 0; y < H; y++)
  {
    float phase = y * 22 / 256.0f;
    int a = (beat(t, 24, 0, W - 1, phase) + beat(t, 17, 0, W - 1, phase + 0.5f)) / 2;
    int b = (beat(t, 24, 0, W - 1, phase + 0.5f) + beat(t, 17, 0, W - 1, phase + 0.75f)) / 2;
    if (((y + (int)(t * 6)) & 3) == 0) continue;

    int steps = abs(a - b) + 1;
    for (int k = 1; k <= steps; k++)
    {
      int x = a + (k - 1) * (b >= a ? 1 : -1);
      float level = (float)k / steps;
      this->effectCanvas[x + y * W] = mixColor(bg, mixColor(second, fg, level), level);
    }
    this->effectCanvas[a + y * W] = second;
    this->effectCanvas[b + y * W] = fg;
  }
}

void LEDFunctionsClass::drawSpaceships(float t, palette_entry bg, palette_entry fg, palette_entry second)
{
  static const int8_t directions[8][2] =
      {{0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};
  static const int8_t turns[3] = {-1, 1, 2};

  if (this->effectFrame % 55 == 0)
    this->shipHeading = (this->shipHeading + turns[random(3)] + 8) % 8;
  int dx = directions[this->shipHeading][0];
  int dy = directions[this->shipHeading][1];

  // shift the fading trails one pixel, iterating against the direction of movement
  for (int j = 0; j < H; j++)
  {
    int y = dy > 0 ? H - 1 - j : j;
    for (int i = 0; i < W; i++)
    {
      int x = dx > 0 ? W - 1 - i : i;
      int fromX = x - dx, fromY = y - dy;
      bool inside = fromX >= 0 && fromX < W && fromY >= 0 && fromY < H;
      this->effectCanvas[x + y * W] =
          inside ? mixColor(bg, this->effectCanvas[fromX + fromY * W], 0.72f) : bg;
    }
  }

  for (int i = 0; i < 4; i++)
  {
    int x = beat(t, 12 + 3 * i, 1, W - 2, i * 0.27f);
    int y = beat(t, 17 + 2 * i, 1, H - 2, i * 0.41f);
    this->effectCanvas[x + y * W] = mixColor(fg, second, i / 3.0f);
  }
}
