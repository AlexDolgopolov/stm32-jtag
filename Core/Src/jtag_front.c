#include "jtag_front.h"
#include "jtag.h"

uint32_t read_reg(uint16_t regno){
  // command arc

  while(1){
    send_dmi_packet(0b01, 0x0, 0x16); // read abstractcs
    dmi_packet_td rvalue = send_dmi_packet(0b00, 0x0, 0x00); // nop with read
    if(rvalue.data.abstract_bits.busy == 0 && (rvalue.op == 0x0)){
      break;
    }
  }

  dmi_data_t read_cmd;
  read_cmd.command_bits.cmdtype = 0;
  read_cmd.command_bits.aarsize = 2;
  read_cmd.command_bits.write = 0;
  read_cmd.command_bits.regno = regno;
  read_cmd.command_bits.transfer = 1;

  send_dmi_packet(0b10, (uint32_t)read_cmd.raw, 0x17); // write command

  while(1){
    send_dmi_packet(0b01, 0x0, 0x16); // read abstractcs
    dmi_packet_td rvalue = send_dmi_packet(0b00, 0x0, 0x00); // nop with read
    if(rvalue.data.abstract_bits.cmderr != 0x0){
      send_dmi_packet(0b10, 0x00000700, 0x16);
    }
    if(rvalue.data.abstract_bits.busy == 0 && 
      (rvalue.op == 0x0) &&
      (rvalue.data.abstract_bits.cmderr == 0x0)
      ){
      break;
    }
  }
  uint32_t retval = 0;
  // data0 arc
  while(1){
    send_dmi_packet(0b01, 0x0, 0x04); // read abstractcs
    dmi_packet_td rvalue = send_dmi_packet(0b00, 0x0, 0x00); // nop with read
    if(rvalue.op == 0x0){
      retval = rvalue.data.raw;
      break;
    }
  }
  return retval;
}

uint32_t read_mem(uint32_t address){
  // write d1 with address

  send_dmi_packet(0b10, address, 0x05); // write data1

  // command arc
  dmi_data_t read_cmd;
  read_cmd.command_bits.regno = 0;
  read_cmd.command_bits.write = 0;
  read_cmd.command_bits.transfer = 0;
  read_cmd.command_bits.postexec = 0;
  read_cmd.command_bits.aarpostincrement = 0;
  read_cmd.command_bits.aarsize = 2;
  read_cmd.command_bits.cmdtype = 2;
  read_cmd.command_bits.aamvirtual = 0;

  send_dmi_packet(0b10, (uint32_t)read_cmd.raw, 0x17); // write command

  while(1){
    send_dmi_packet(0b01, 0x0, 0x16); // read abstractcs
    dmi_packet_td rvalue = send_dmi_packet(0b00, 0x0, 0x00); // nop with read
    if(rvalue.data.abstract_bits.cmderr != 0x0){
      send_dmi_packet(0b10, 0x00000700, 0x16);
    }
    if(rvalue.data.abstract_bits.busy == 0 && 
      (rvalue.op == 0x0) &&
      (rvalue.data.abstract_bits.cmderr == 0x0)
      ){
      break;
    }
  }
  uint32_t retval = 0;
  // data0 arc
  while(1){
    send_dmi_packet(0b01, 0x0, 0x04); // read data0
    dmi_packet_td rvalue = send_dmi_packet(0b00, 0x0, 0x00); // nop with read
    if(rvalue.op == 0x0){
      retval = rvalue.data.raw;
      break;
    }
  }
  return retval;
}


void write_reg(uint16_t regno, uint32_t regval){

  while(1){
    send_dmi_packet(0b01, 0x0, 0x16); // read abstractcs
    dmi_packet_td rvalue = send_dmi_packet(0b00, 0x0, 0x00); // nop with read
    if(rvalue.data.abstract_bits.busy == 0 && (rvalue.op == 0x0)){
      break;
    }
  }

  send_dmi_packet(0b10, regval, 0x04); // write data0 with regval

  // command arc
  dmi_data_t read_cmd;
  read_cmd.command_bits.cmdtype = 0;
  read_cmd.command_bits.aarsize = 2;
  read_cmd.command_bits.write = 1;
  read_cmd.command_bits.regno = regno;
  read_cmd.command_bits.transfer = 1;

  send_dmi_packet(0b10, (uint32_t)read_cmd.raw, 0x17); // write command

  while(1){
    send_dmi_packet(0b01, 0x0, 0x16); // read abstractcs
    dmi_packet_td rvalue = send_dmi_packet(0b00, 0x0, 0x00); // nop with read
    if(rvalue.data.abstract_bits.cmderr != 0x0){
      send_dmi_packet(0b10, 0x00000700, 0x16);
    }
    if(rvalue.data.abstract_bits.busy == 0 && 
      (rvalue.op == 0x0) &&
      (rvalue.data.abstract_bits.cmderr == 0x0)
      ){
      break;
    }
  }
}

void write_mem(uint32_t address, uint32_t regval){

  send_dmi_packet(0b10, regval, 0x04); // write data0 with regval
  send_dmi_packet(0b10, address, 0x05); // write data1 with address

  // command arc
  dmi_data_t read_cmd;
  read_cmd.command_bits.regno = 0;
  read_cmd.command_bits.write = 1;
  read_cmd.command_bits.transfer = 0;
  read_cmd.command_bits.postexec = 0;
  read_cmd.command_bits.aarpostincrement = 0;
  read_cmd.command_bits.aarsize = 2;
  read_cmd.command_bits.cmdtype = 2;
  read_cmd.command_bits.aamvirtual = 0;

  send_dmi_packet(0b10, (uint32_t)read_cmd.raw, 0x17); // write command

  while(1){
    send_dmi_packet(0b01, 0x0, 0x16); // read abstractcs
    dmi_packet_td rvalue = send_dmi_packet(0b00, 0x0, 0x00); // nop with read
    if(rvalue.data.abstract_bits.cmderr != 0x0){
      send_dmi_packet(0b10, 0x00000700, 0x16);
    }
    if(rvalue.data.abstract_bits.busy == 0 && 
      (rvalue.op == 0x0) &&
      (rvalue.data.abstract_bits.cmderr == 0x0)
      ){
      break;
    }
  }
}

static void set_step(){
	uint32_t dcsr_value = read_reg(0x7b0);
	dcsr_value |= 1 << 2; // step bit
	write_reg(0x7b0, dcsr_value);
}

void step(){
    set_step();
    resume();
    wait_halt();
    halt();
}

void halt(){
  dmi_packet_td pct2 = send_dmi_packet(0b10, 0x80000001, 0x10); // write ctrl

  while(1){
    // wait until core is halt
    dmi_packet_td read_pctstat = send_dmi_packet(0b01, 0x0, 0x11); // read dmistat
    dmi_packet_td pctstat = send_dmi_packet(0b00, 0x0, 0x00); // nop with read
    if(pctstat.op == 0x0 && pctstat.data.dmstatus_bits.allhalted == 0x1 && pctstat.data.dmstatus_bits.allrunning == 0x0){
      break;
    } else {
      // add timeout
      dmi_packet_td halt = send_dmi_packet(0b10, 0x80000001, 0x10); // write ctrl
    }
  }
}

void resume(){
	dmi_packet_td pct2 = send_dmi_packet(0b10, 1 | (1 << 30), 0x10); // write ctrl with resume request
	while(1){
		dmi_packet_td read_pctstat = send_dmi_packet(0b01, 0x0, 0x11); // read dmistat
    	dmi_packet_td pctstat = send_dmi_packet(0b00, 0x0, 0x00); // nop with read
    	if(pctstat.op == 0x0 && pctstat.data.dmstatus_bits.allresumeack == 0x1){
    	  break;
    	}
	}
}

void wait_halt(){
  // add timeout
  while(1){
    // wait until core is halt
    dmi_packet_td read_pctstat = send_dmi_packet(0b01, 0x0, 0x11); // read dmistat
    dmi_packet_td pctstat = send_dmi_packet(0b00, 0x0, 0x00); // nop with read
    if(pctstat.op == 0x0 && pctstat.data.dmstatus_bits.allhalted == 0x1 && pctstat.data.dmstatus_bits.allrunning == 0x0){
      break;
    }
  }
}

void reset(){
  send_dmi_packet(0b10, 1 | (1 << 1) | (1 << 31), 0x10); // write ctrl with reset halt request
  delay_us(2000); // wait 2 ms
  send_dmi_packet(0b10, 1 | (1 << 31), 0x10); // write ctrl with reset halt request
  wait_halt();
}

void set_breakpoint(uint32_t address){
  write_reg(0x7a0, 0);
  write_reg(0x7a1, (2 << 28) | (1 << 27) | (1 << 2) | (1 << 12) | (1 << 6));
  write_reg(0x7a2, address);
}
