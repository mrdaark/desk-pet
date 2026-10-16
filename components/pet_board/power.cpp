#include "pet/power.hpp"
#include "bsp/esp-bsp.h"
#include "driver/i2c_master.h"
#include <cstdint>
namespace pet {
namespace {
i2c_master_dev_handle_t pmu=nullptr;
bool read(uint8_t reg,uint8_t& value){return pmu&&i2c_master_transmit_receive(pmu,&reg,1,&value,1,5)==ESP_OK;}
bool write(uint8_t reg,uint8_t value){uint8_t data[]={reg,value};return pmu&&i2c_master_transmit(pmu,data,2,5)==ESP_OK;}
void close(){if(pmu){i2c_master_bus_rm_device(pmu);pmu=nullptr;}}
}
bool power_init(){
 close();auto bus=bsp_i2c_get_handle();if(!bus)return false;
 i2c_device_config_t cfg={};cfg.dev_addr_length=I2C_ADDR_BIT_LEN_7;cfg.device_address=0x34;cfg.scl_speed_hz=400000;
 if(i2c_master_bus_add_device(bus,&cfg,&pmu)!=ESP_OK){pmu=nullptr;return false;}
 uint8_t id=0,enable=0,timing=0;
 // AXP2101 datasheet: 0x22 bits1:0 enable long-press and select OFF (not reset);
 // 0x27 bits3:2 = 01 selects a six-second hardware fallback.
 if(!read(0x03,id)||id!=0x4a||!read(0x22,enable)||!read(0x27,timing)||
    !write(0x27,uint8_t((timing&0xf3)|0x04))||!write(0x22,uint8_t((enable&0xfe)|0x02))){close();return false;}
 return true;
}
bool power_off(){
 uint8_t value=0;
 // REG10 bit0 requests PMU soft power-off, not ESP32 deep sleep.
 return read(0x10,value)&&write(0x10,uint8_t(value|1));
}
bool power_read_battery(BatteryStatus& out){
 out={};uint8_t status=0;
 // REG00 bit3 reports actual battery presence, including with USB attached.
 if(!read(0x00,status))return false;
 if((status&8)==0)return true;
 out.present=true;
 uint8_t direction=0,gauge=0,percent=0;
 if(read(0x01,direction))out.charging=((direction>>5)&3)==1;
 // Do not display a plausible-looking percentage if the gauge is disabled.
 if(read(0x18,gauge)&&(gauge&8)&&read(0xa4,percent)&&percent<=100)out.percent=percent;
 return true;
}
}
