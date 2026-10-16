#include "pet/power.hpp"
#include "driver/i2c_master.h"
#include <cassert>
#include <cstring>
#include <iostream>
static uint8_t regs[256]={};static bool fail=false;static int writes=0;
i2c_master_bus_handle_t bsp_i2c_get_handle(){return reinterpret_cast<void*>(1);}
esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t,const i2c_device_config_t*c,i2c_master_dev_handle_t*h){assert(c->device_address==0x34);*h=reinterpret_cast<void*>(2);return ESP_OK;}
esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t){return ESP_OK;}
esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t,const uint8_t*tx,size_t,uint8_t*rx,size_t n,int timeout){assert(timeout<=10);if(fail)return 1;std::memcpy(rx,regs+tx[0],n);return ESP_OK;}
esp_err_t i2c_master_transmit(i2c_master_dev_handle_t,const uint8_t*tx,size_t n,int timeout){assert(n==2&&timeout<=10);if(fail)return 1;++writes;regs[tx[0]]=tx[1];return ESP_OK;}
int main(){
 assert(!pet::power_off());
 regs[3]=0;assert(!pet::power_init());assert(writes==0);
 regs[3]=0x4a;regs[0x22]=0xa5;regs[0x27]=0xb3;
 assert(pet::power_init());
 assert(regs[0x22]==0xa6); // Enable button off; select power-off, retain protection bits.
 assert(regs[0x27]==0xb7); // Six seconds; preserve startup and IRQ timing.
 pet::BatteryStatus battery;
 assert(pet::power_read_battery(battery)&&!battery.present);
 regs[0]=8;regs[1]=0x20;regs[0x18]=8;regs[0xa4]=73;
 assert(pet::power_read_battery(battery)&&battery.present&&battery.percent==73&&battery.charging);
 regs[1]=0x40;regs[0xa4]=0;
 assert(pet::power_read_battery(battery)&&battery.percent==0&&!battery.charging);
 regs[0xa4]=255;assert(pet::power_read_battery(battery)&&battery.percent==-1);
 regs[0x18]=0;regs[0xa4]=50;
 assert(pet::power_read_battery(battery)&&battery.present&&battery.percent==-1);
 regs[0]=0;assert(pet::power_read_battery(battery)&&!battery.present&&battery.percent==-1);
 fail=true;assert(!pet::power_read_battery(battery));fail=false;
 regs[0x10]=0x58;assert(pet::power_off());assert(regs[0x10]==0x59);
 fail=true;assert(!pet::power_off());assert(!pet::power_init());
 fail=false;assert(!pet::power_off()); // Failed init must not leave a live handle.
 std::cout<<"power: PMU detection, hardware shutdown timing and soft-off passed\n";
}
