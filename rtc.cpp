/* Honeywell Series 16 emulator
 *
 * Copyright (C) 2011, 2026  Adrian Wise
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA  02111-1307 USA
 */
#include "rtc.hpp"

#include <cstdlib>
#include <cstdio>
#include <cstring>

#include "iodev.hpp"
#include "stdtty.hpp"

#include "proc.hpp"

#define SMK_MASK (1 << (16-16))

#define RATE 60 /* Ticks per second */
#define PERIOD (1000000 / RATE) /* Microseconds between ticks */
#define iEvent(x) static_cast<int>(Event::x)

using namespace h16;

RTC::RTC(IoToPIntf &_p)
  : IoDev(_p)
{
  master_clear();
}

void RTC::master_clear()
{
  interrupting = false;
  mask = 0;
  running = false;
  tick_queued = false; // Master clear discards queued events
};

/*
 * The clock source is free-running: ticks fall on multiples of
 * PERIOD microseconds whether or not the clock is enabled, so the
 * remainder of the current time gives the time to the next tick.
 *
 * Rounding between microseconds and half-cycles means a TICK can be
 * handled up to 1us before its due time, so a time 1us before a tick
 * counts as being at that tick (otherwise it would tick again 1us
 * later).
 */
void RTC::queue_next_tick()
{
  const uint64_t now = p.get_microseconds() + 1;
  p.queue(PERIOD - (now % PERIOD) + 1, *this, iEvent(TICK));
  tick_queued = true;
}

void RTC::ocp(uint16_t instr)
{
  switch(instr & 01700) {
  case 00000: /* Reset interrupt request and start clock */
    interrupting = false;
    p.clear_interrupt(SMK_MASK);
    // The clock source (mains, or the H316's R/C oscillator) runs
    // continuously; starting the clock only enables its ticks, so the
    // first tick comes at the source's next tick, not a full period
    // after this OCP. If a TICK is still queued (the clock is running,
    // or was stopped less than a period ago) it is already that tick.
    if (!tick_queued) {
      queue_next_tick();
    }
    running = true;
    break;
    
  case 00200: /* Reset interrupt request and stop clock */
    interrupting = false;
    p.clear_interrupt(SMK_MASK);
    running = false;
    break;
    
  default:
    p.anomaly(IoToPIntf::Level::ERROR, message(instr));
  }
}

IoStatus RTC::sks(uint16_t instr)
{
  bool r = false;

  switch(instr & 01500) { // Actual hardware ignores ADB09
  case 00000: r = !(interrupting && mask); break;
    
  default:
    p.anomaly(IoToPIntf::Level::ERROR, message(instr));
  }
  
  return status(r);
}

void RTC::smk(uint16_t _mask)
{
  mask = _mask & SMK_MASK;

  if (interrupting && mask)
    p.set_interrupt(mask);
  else
    p.clear_interrupt(SMK_MASK);
}

void RTC::event(int reason)
{
  Event event {static_cast<Event>(reason)};

  switch(event) {
  case Event::MASTER_CLEAR:
    master_clear();
    break;
    
  case Event::TICK:
    tick_queued = false;
    if (running) {
      queue_next_tick();
      /* Request a single execution cycle on CPU */
      p.set_break(0, true);
    }
    break;
    
  case Event::ROLLOVER:
    interrupting = true;
    
    if (interrupting && this->mask)
      p.set_interrupt(this->mask);
    break;
    
  default:
    p.anomaly(IoToPIntf::Level::FATAL, uxReason(reason));
    break;
  }
}

DEFINE_UNEXPECTED_INA(RTC)
DEFINE_UNEXPECTED_OTA(RTC)
DEFINE_NULL_SET_FILENAME(RTC)
DEFINE_UNEXPECTED_DMC(RTC)

DEFINE_STD_NAME(RTC)
