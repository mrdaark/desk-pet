#include "pet/imu.hpp"
#include "bsp/esp-bsp.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include <cstdint>
namespace pet {
namespace {
i2c_master_dev_handle_t sensor=nullptr;
bool read(uint8_t reg,uint8_t* bytes,size_t count){return sensor&&i2c_master_transmit_receive(sensor,&reg,1,bytes,count,5)==ESP_OK;}
bool write(uint8_t reg,uint8_t value){uint8_t bytes[]={reg,value};return i2c_master_transmit(sensor,bytes,2,5)==ESP_OK;}
void close(){if(sensor){i2c_master_bus_rm_device(sensor);sensor=nullptr;}}
int16_t signed_le(const uint8_t* p){uint16_t raw=uint16_t(p[0])|(uint16_t(p[1])<<8);return static_cast<int16_t>(raw);}
}
bool imu_init(){
 close();auto bus=bsp_i2c_get_handle();if(!bus)return false;
 for(uint16_t address:{uint16_t(0x6b),uint16_t(0x6a)}){
  i2c_device_config_t cfg={};cfg.dev_addr_length=I2C_ADDR_BIT_LEN_7;cfg.device_address=address;cfg.scl_speed_hz=400000;
  if(i2c_master_bus_add_device(bus,&cfg,&sensor)!=ESP_OK){sensor=nullptr;continue;}
  uint8_t id=0;
  if(!read(0x00,&id,1)||id!=0x05){close();continue;}
  // QMI8658: CTRL7 disable sensors; CTRL1 little-endian/address increment;
  // CTRL2 +/-4g, 125Hz; CTRL5 unfiltered; CTRL7 accelerometer only.
  if(!write(0x08,0)||!write(0x02,0x40)||!write(0x03,0x16)||!write(0x06,0)||!write(0x08,1)){close();return false;}
  ESP_LOGI("pet.imu","QMI8658 at 0x%02x: auto rotation enabled",address);
  return true;
 }
 ESP_LOGW("pet.imu","QMI8658 unavailable; keeping fixed orientation");return false;
}
bool imu_read(Accel& sample){
 uint8_t status=0,data[6]={};
 if(!read(0x2e,&status,1)||(status&1)==0||!read(0x35,data,6))return false;
 sample={signed_le(data)/8192.0f,signed_le(data+2)/8192.0f,signed_le(data+4)/8192.0f};return true;
}
}
