#include "pet/robot.hpp"
#include "pet/character_layout.hpp"
#include <array>
#include <cmath>
#include <cstddef>

extern const uint8_t imp_frames[] asm("_binary_imp_frames_bin_start");
namespace pet {
namespace {
constexpr size_t width=80,height=104,frame_size=width*height*4;
lv_obj_t *root=nullptr,*image=nullptr;
std::array<lv_image_dsc_t,32> frames{};
unsigned active_sequence=8;Millis sequence_started=0;
unsigned previous=32;
unsigned applied_scale=0;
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
 root=parent;previous=32;active_sequence=8;sequence_started=0;applied_scale=512;
 for(size_t i=0;i<frames.size();i++){
  auto& f=frames[i];f={};
  f.header.magic=LV_IMAGE_HEADER_MAGIC;f.header.cf=LV_COLOR_FORMAT_ARGB8888;
  f.header.w=width;f.header.h=height;f.header.stride=width*4;
  f.data_size=frame_size;f.data=imp_frames+i*frame_size;
 }
 image=lv_image_create(parent);lv_obj_set_pos(image,78,8);
 lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(image,LV_OBJ_FLAG_SCROLLABLE);
 lv_image_set_pivot(image,0,0);lv_image_set_scale(image,512);lv_image_set_antialias(image,false);
 lv_image_set_src(image,&frames[0]);
}
void robot_render(Mood mood,Millis now,bool attention,Millis elapsed,bool expanded){
 auto layout=character_layout(expanded);
 unsigned scale=expanded?768:512;
 if(applied_scale!=scale){applied_scale=scale;lv_image_set_scale(image,scale);lv_obj_set_size(root,layout.width,layout.height);}
 // Alerts and completion keep their own animation during notification attention.
 bool greeting=attention&&mood!=Mood::Alert&&mood!=Mood::Done;
 unsigned sequence=greeting?7:pose(mood);
 if(sequence!=active_sequence){active_sequence=sequence;sequence_started=now;}
 Millis clock=greeting?elapsed:(now>=sequence_started?now-sequence_started:0);
 unsigned phase=0;
 if(sequence==0){
  // Rest with open eyes, then half-closed -> blink -> reopening.
  auto blink=clock%2900;
  if(blink>=2600)phase=1+unsigned((blink-2600)/100);
 }else{
  constexpr unsigned interval[]={0,120,240,120,160,180,600,120};
  phase=unsigned((clock/interval[sequence])%4);
 }
 unsigned selected=sequence*4+phase;
 if(selected!=previous){lv_image_set_src(image,&frames[selected]);previous=selected;}
 int bob=mood==Mood::Sleep?0:int(std::sin(double(now)/800)*3);
 int drift=int(std::sin(double(now)/47000)*4);
 int jump=attention?int(std::abs(std::sin(double(elapsed)/150))*14):0;
 lv_obj_set_pos(root,layout.x+drift,attention?layout.y-jump:layout.y+bob);
 int typing=mood==Mood::Working&&!attention?int((now/160)%2):0;
 int wave=greeting?int(std::sin(double(elapsed)/90)*2):0;
 lv_obj_set_pos(image,(expanded?97:78)+wave,8+typing);
}
}
