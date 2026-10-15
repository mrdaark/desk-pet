#include "pet/imu.hpp"
#include "driver/i2c_master.h"
#include <cassert>
#include <cstring>
#include <iostream>
static int available=0x6b;static uint16_t addr=0;static uint8_t regs[256]={};static bool bus_fail=false;
i2c_master_bus_handle_t bsp_i2c_get_handle(){return reinterpret_cast<void*>(1);}
esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t,const i2c_device_config_t*c,i2c_master_dev_handle_t*h){addr=c->device_address;*h=reinterpret_cast<void*>(2);return ESP_OK;}
esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t){return ESP_OK;}
esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t,const uint8_t*tx,size_t,uint8_t*rx,size_t n,int timeout){assert(timeout<=10);if(bus_fail||addr!=available)return 1;std::memcpy(rx,regs+tx[0],n);return ESP_OK;}
esp_err_t i2c_master_transmit(i2c_master_dev_handle_t,const uint8_t*tx,size_t n,int timeout){assert(timeout<=10);if(bus_fail)return 1;assert(n==2);regs[tx[0]]=tx[1];return ESP_OK;}
int main(){
 regs[0]=5;assert(pet::imu_init());assert(regs[2]==0x40&&regs[3]==0x16&&regs[8]==1);
 pet::Accel a{};assert(!pet::imu_read(a));regs[0x2e]=1;
 // +1g, -0.5g, +0.25g, signed little endian at +/-4g.
 uint8_t data[]={0,0x20,0,0xf0,0,8};std::memcpy(regs+0x35,data,6);
 assert(pet::imu_read(a));assert(a.x==1&&a.y==-.5f&&a.z==.25f);
 bus_fail=true;assert(!pet::imu_read(a));bus_fail=false;
 available=0x6a;assert(pet::imu_init());assert(addr==0x6a);
 available=-1;assert(!pet::imu_init());assert(!pet::imu_read(a));
 std::cout<<"imu: detection, fallback address, configuration, signed sample and bus failure passed\n";
}
