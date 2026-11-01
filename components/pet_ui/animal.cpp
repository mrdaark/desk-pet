#include "pet/robot.hpp"
#include "pet/character_layout.hpp"
#include "sdkconfig.h"
#include <array>
#include <cmath>
#include <cstddef>

#if defined(CONFIG_PET_CHARACTER_GOOSE) && CONFIG_PET_CHARACTER_GOOSE
extern const uint8_t animal_frames[] asm("_binary_goose_frames_bin_start");
#elif defined(CONFIG_PET_CHARACTER_MANUL) && CONFIG_PET_CHARACTER_MANUL
extern const uint8_t animal_frames[] asm("_binary_manul_frames_bin_start");
#else
#error "animal.cpp requires a goose or manul character selection"
#endif

namespace pet {
namespace {
constexpr size_t width=128,height=128,frame_size=width*height*4;
lv_obj_t *root=nullptr,*image=nullptr;
std::array<lv_image_dsc_t,32> frames{};
unsigned active_sequence=8,previous=32,applied_scale=0;
Millis sequence_started=0;
unsigned pose(Mood mood){
 switch(mood){
 case Mood::Working:return 1;
 case Mood::Waiting:return 2;
 case Mood::Done:return 3;
 case Mood::Happy:return 4;
 case Mood::Alert:return 5;
 case Mood::Sleep:return 6;
 default:return 0;
 }
}
}
void robot_init(lv_obj_t* parent){
 root=parent;previous=32;active_sequence=8;sequence_started=0;applied_scale=0;
 for(size_t i=0;i<frames.size();i++){
  auto& f=frames[i];f={};
  f.header.magic=LV_IMAGE_HEADER_MAGIC;f.header.cf=LV_COLOR_FORMAT_ARGB8888;
  f.header.w=width;f.header.h=height;f.header.stride=width*4;
  f.data_size=frame_size;f.data=animal_frames+i*frame_size;
 }
 image=lv_image_create(parent);
 lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(image,LV_OBJ_FLAG_SCROLLABLE);
 lv_image_set_pivot(image,0,0);lv_image_set_antialias(image,true);
 lv_image_set_src(image,&frames[0]);
}
void robot_render(Mood mood,Millis now,bool attention,Millis elapsed,bool expanded){
 auto layout=character_layout(expanded);
 unsigned scale=expanded?608:384; // Smooth 304x304 / 192x192 cartoons, no pixel-art filtering.
 if(applied_scale!=scale){
  applied_scale=scale;lv_image_set_scale(image,scale);
  lv_obj_set_size(root,layout.width,layout.height);
 }
 // A result or alarm shows its own pose immediately, even during attention.
 bool greeting=attention&&mood!=Mood::Alert&&mood!=Mood::Done;
 unsigned sequence=greeting?7:pose(mood);
 if(sequence!=active_sequence){active_sequence=sequence;sequence_started=now;}
 Millis clock=greeting?elapsed:(now>=sequence_started?now-sequence_started:0);
 unsigned phase=0;
 if(sequence==0){
  auto blink=clock%2900;
  if(blink>=2600)phase=1+unsigned((blink-2600)/100);
 }else{
  constexpr unsigned interval[]={0,140,260,140,180,160,600,140};
  phase=unsigned((clock/interval[sequence])%4);
 }
 unsigned selected=sequence*4+phase;
 if(selected!=previous){lv_image_set_src(image,&frames[selected]);previous=selected;}
 int bob=mood==Mood::Sleep?0:int(std::sin(double(now)/800)*3);
 int drift=int(std::sin(double(now)/47000)*4);
 int jump=attention?int(std::abs(std::sin(double(elapsed)/150))*14):0;
 lv_obj_set_pos(root,layout.x+drift,attention?layout.y-jump:layout.y+bob);
 lv_obj_set_pos(image,(layout.width-int(width*scale/256))/2,8);
}
}
