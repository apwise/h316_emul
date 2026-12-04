/* Honeywell Series 16 emulator
 *
 * Copyright (C) 1997, 1998, 1999, 2004, 2005, 2026  Adrian Wise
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
#ifndef _PTP_HPP_
#define _PTP_HPP_

#include "p_to_io_intf.hpp"
#include "iodev.hpp"
#include "tty_file.hpp"

namespace h16 {
  
  class PTP : public PToIoIntf, public IoDev
  {
  public:
    PTP(IoToPIntf &_p);

    IoStatus ina(uint16_t instr, int16_t &data);
    IoStatus sks(uint16_t instr);
    IoStatus ota(uint16_t instr, int16_t data);
    void ocp(uint16_t instr);
    void smk(uint16_t _mask);

    void event(int reason);
    void set_filename(const std::string &_filename, unsigned subdevice); 

    void dmc(unsigned dmc_dev, int16_t &data, bool erl);

    const char *name() const;
  
  private:
    enum Event {
      MASTER_CLEAR = EVENT_MASTER_CLEAR,
      CHARACTER,
    };

    void master_clear();
    void turn_power_on();

    TTY_file tty_file;
    std::string filename;
  
    bool ready;
    bool power_on;
  
    uint16_t mask;
  };
}
#endif // _PTP_HPP_
