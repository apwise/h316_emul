/* Honeywell Series 16 emulator
 *
 * Copyright (C) 2018, 2026  Adrian Wise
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

#include <cstdlib>
#include <cstring>
#include <iostream>

#include "iodev.hpp"
#include "stdtty.hpp"

#include "proc.hpp"
#include "vdmc.hpp"

using namespace h16;

VDMC::VDMC(IoToPIntf &_p, unsigned _cc_addr)
  : IoDev(_p)
  , cc_addr(_cc_addr)
{
  master_clear();
}

const char *VDMC::name() const {
  return "VDMC";
}

void VDMC::master_clear()
{
  unsigned int i;
  
  intr_mask = false;
  channel = 0;
  busy.reset();
  chn_interrupt.reset();
  unexpected_trfr.reset();
  input_mode.reset();

  for (i=0; i<NUM_CHANNELS; i++) {
    trfr_size[i] = 0;
    data_prng[i] = ~0;
    time_prng[i] = ~0;
    time_ctrl[i] = 0;
    checksum[i] = 0;
    trfr_cntr[i] = 0;
    pending_transfers[i] = 0;
    last_pending[i] = false;
    error_bits[i].reset();
  }
}

void VDMC::reload_time_cntr(unsigned int chan)
{
  unsigned int time_cntr = time_ctrl[chan] & 0x0fff;

  unsigned int mask = (1 << ((time_ctrl[chan] >> 12) & 0x000f)) - 1;

  time_cntr += (time_prng[chan] & mask);

  if (mask != 0) {
    time_prng[chan] = (( time_prng[chan] >> 1) ^
                       ((time_prng[chan]  & 1) ? PRNG_TAPS : 0));
  }

  int reason = static_cast<int>(Event::TIMER) + chan;
  p.queue_hc(time_cntr, *this, reason);
}

bool VDMC::chan_error(unsigned int chan)
{
  bool r = false;
  if (unexpected_trfr[chan] ||
      error_bits[chan].any() ||
      (checksum[chan] != 0)) {
    r = true;
  }
  return r;
}

bool VDMC::interrupts(int16_t *chan)
{
  bool r = false;
  unsigned int i;
  
  if (chan) {
    *chan = ~0;
  }
  
  for (i=0; i < NUM_CHANNELS; i++) {
    if (chn_interrupt[i]) {
      r = true;
      if (chan) {
        *chan = i;
      }
      break;
    }
  }

  return r;
}

void VDMC::evaluate_interrupts()
{
  if (interrupts() && intr_mask) {
    p.set_interrupt(SMK_MASK);
    //cout << "Interrupt requested" << endl;
  } else {
    p.clear_interrupt(SMK_MASK);
    //cout << "Interrupt cleared" << endl;
  }
}

IoStatus VDMC::ina(uint16_t instr, int16_t &data)
{
  IoStatus status = IoStatus::READY;
  
  if (is_central(instr)) {
    switch(function_code(instr)) {
    case INA_CHAN_SLCT: data = channel; break;
    case INA_INTR_CHAN: (void) interrupts(&data);
      //cout << "INA_INTR_CHAN: " << dec << data << endl;
      break;
    case INA_ERR_CHAN:
      data = ~0;
      for (unsigned int i = 0; i < NUM_CHANNELS; i++) {
        if (unexpected_trfr[i]) {
          data = i;
          break;
        }
      }
      break;
    default: status = IoStatus::WAIT;
    }
  } else {
    switch(function_code(instr)) {
    case INA_TRFR_SIZE: data =  trfr_size[channel]; break;
    case INA_DATA_PRNG: data =  data_prng[channel]; break;
    case INA_TIME_PRNG: data =  time_prng[channel]; break;
    case INA_TIME_CTRL: data =  time_ctrl[channel]; break;
    case INA_CHAN_ERRS:
      data = (((unsigned int) unexpected_trfr[channel]) |
              (error_bits[channel].to_ulong()            <<   1) |
              (((unsigned int) (checksum[channel] != 0)) << (1+numErrorBits)));
      //cout << "INA_CHAN_ERRS: " << " data = " << data << endl;
      break;
    default: status = IoStatus::WAIT;
    }
  }
  
  return status;
}

IoStatus VDMC::ota(uint16_t instr, int16_t data)
{
  IoStatus status = IoStatus::READY;

  if (is_central(instr)) {
    switch(function_code(instr)) {
    case OTA_CHAN_SLCT: channel = data & 0xf; break;
    default: status = IoStatus::WAIT;
    }
  } else {
    switch(function_code(instr)) {
    case OTA_TRFR_SIZE: trfr_size[channel] = data;
      //cout << "trfr_size[" << channel << "] = " << hex << data << endl;
      break;
    case OTA_DATA_PRNG: data_prng[channel] = data; break;
    case OTA_TIME_PRNG: time_prng[channel] = data; break;
    case OTA_TIME_CTRL: time_ctrl[channel] = data; break;
    default: status = IoStatus::WAIT;
    }
  }
  return status;
}

IoStatus VDMC::sks(uint16_t instr)
{
  IoStatus status = IoStatus::READY;

  if (is_central(instr)) {
    switch(function_code(instr)) {
    case SKS_NOT_BUSY:  if (busy.any())            status = IoStatus::WAIT; break;
    case SKS_NOT_INTR:  if (interrupts())          status = IoStatus::WAIT; break;
    case SKS_NTRFR_ERR: if (unexpected_trfr.any()) status = IoStatus::WAIT; break;
    default:                                       status = IoStatus::WAIT;
    }
  } else {
    switch(function_code(instr)) {
    case SKS_NOT_BUSY: if (busy[channel])          status = IoStatus::WAIT; break;
    case SKS_NO_ERROR: if (chan_error(channel))    status = IoStatus::WAIT; break;
    case SKS_NOT_INTR: if (chn_interrupt[channel]) status = IoStatus::WAIT; break;
    default:                                       status = IoStatus::WAIT;
    }
  }
  return status;
}

void VDMC::ocp(uint16_t instr)
{
  if (is_central(instr)) {
    switch(function_code(instr)) {
    case OCP_CLEAR_ERR: unexpected_trfr.reset(); break;
    default: break; /* Do nothing */
    }
  } else {
    bool start = false;
    switch(function_code(instr)) {
    case OCP_STRT_OUTP: input_mode[channel] = false; start = true; break;
    case OCP_STRT_INPT: input_mode[channel] = true;  start = true; break;
    case OCP_CLEAR_INT: chn_interrupt[channel] = false; evaluate_interrupts(); break;
    case OCP_CLEAR_ERR: error_bits[channel].reset(); break;
    default: break; /* Do nothing */
    }

    if (start) {
      //cout << "Start channel " << channel << endl;
      trfr_cntr[channel] = trfr_size[channel] - 1;
      pending_transfers[channel] = 0;
      last_pending[channel] = false;
      checksum[channel] = 0;
      chn_interrupt[channel] = false;
      evaluate_interrupts();
      error_bits[channel].reset();
      reload_time_cntr(channel);
      busy[channel] = true;
      //cout << "Busy = " << busy << endl;
    }
  }
}

void VDMC::smk(uint16_t mask)
{
  intr_mask = (mask & SMK_MASK);

  evaluate_interrupts();
}

void VDMC::event(int reason)
{
  const int timer = static_cast<int>(Event::TIMER);
  if ((reason >= timer           ) &&
      (reason < (timer + ((int) NUM_CHANNELS)))) {
    unsigned int chan = reason - timer;
    if (pending_transfers[chan] == 0) {
      p.set_break(chan+1, true);
    }
    pending_transfers[chan]++;
    if (trfr_cntr[chan] == 0) {
      //cout << "Request LAST chan " << chan << endl;
      last_pending[chan] = true;
    } else {
      //cout << "Request chan " << chan
      //     << " trfr_cntr = " << trfr_cntr[chan]
      //     << endl;
      trfr_cntr[chan]--;
      reload_time_cntr(chan);
    }
  } else {
    const Event event {static_cast<Event>(reason)};
    switch(event) {
    case Event::MASTER_CLEAR:
      master_clear();
      break;
      
    default:
      p.anomaly(IoToPIntf::Level::FATAL, uxReason(reason));
      break;
    }
  }
}

void VDMC::dmc(unsigned dmc_dev, int16_t &data, bool erl)
{
  const unsigned chan = dmc_dev;
  
 
  if (pending_transfers[chan] == 0) {
    unexpected_trfr[chan] = true;
  } else {
    const bool last_transfer = ((pending_transfers[chan] == 1) &&
                                last_pending[chan]);
    
    //cout << "Service chan " << chan
    //     << " pending_transfers = " <<  pending_transfers[chan]
    //     << " erl = " << erl << endl;

    pending_transfers[chan]--;
    
    if ((pending_transfers[chan] != 0) && (!erl)) {
      // Keep requesting
      p.set_break(chan + 1, true);
    }
    
    if (erl && (!last_transfer)) {
      error_bits[chan][static_cast<unsigned>(ErrorBits::UNEXPECTED_EOR)] = true;
    } else if (last_transfer && (!erl)) {
      //cout << "Missing EOR" << endl;
      error_bits[chan][static_cast<unsigned>(ErrorBits::MISSING_EOR)] = true;
    }
    
    if (input_mode[chan]) {
      if (last_transfer) {
        data = - (((checksum[chan] & 1) << 15) | (checksum[chan] >> 1));
      } else {
        data = data_prng[chan];
      }
    } else {
      if ((!last_transfer) &&
          ((data & 0xffff) != (data_prng[chan] & 0xffff))) {
        //cout << "Mismatch" << endl;
        error_bits[chan][static_cast<unsigned>(ErrorBits::DATA_MISMATCH)] = true;
      }
    }
    
    checksum[chan] = ((((checksum[chan] & 1) << 15) | (checksum[chan] >> 1)) +
                      data);

    //cout << "DMC " << ((input_mode[chan]) ? "input  " : "output ")
    //     << "data = " << oct << (((unsigned) data) & 0xffff) << " "
    //     << "data_prng = " << oct << (data_prng[chan] & 0xffff)
    //     << endl;

    if (last_transfer) {
      // cout << "Stop channel " << chan << endl;
      busy[chan] = false;
      chn_interrupt[chan] = true;
      evaluate_interrupts();
    } else {
      data_prng[chan] = (( data_prng[chan] >> 1) ^
                         ((data_prng[chan]  & 1) ? PRNG_TAPS : 0));
    }
  }

}

DEFINE_NULL_SET_FILENAME(VDMC)
