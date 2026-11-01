#include "pet/robot.hpp"
#include <cassert>
#include <iostream>
#ifdef CONFIG_PET_CHARACTER_GOOSE
extern const uint8_t test_frames[128*128*4*32] asm("_binary_goose_frames_bin_start")={0};
#else
extern const uint8_t test_frames[128*128*4*32] asm("_binary_manul_frames_bin_start")={0};
#endif
int main(){
 lv_obj_t root;root.w=316;root.h=238;pet::robot_init(&root);
 assert(root.children.size()==1);auto* image=root.children[0];
 const pet::Mood moods[]={pet::Mood::Idle,pet::Mood::Working,pet::Mood::Waiting,pet::Mood::Done,pet::Mood::Happy,pet::Mood::Alert,pet::Mood::Sleep};
 constexpr unsigned interval[]={100,140,260,140,180,160,600};
 constexpr size_t bytes=128*128*4;
 for(unsigned row=0;row<7;row++){
  unsigned start=10000*(row+1);pet::robot_render(moods[row],start);
  for(unsigned phase=0;phase<4;phase++){
   unsigned delta=row==0?(phase?2600+(phase-1)*100:0):phase*interval[row];
   pet::robot_render(moods[row],start+delta);
   assert(image->source->header.w==128&&image->source->header.h==128&&image->source->header.stride==512);
   assert(image->source->data_size==bytes&&image->source->header.cf==LV_COLOR_FORMAT_ARGB8888);
   assert(image->source->data==test_frames+(row*4+phase)*bytes);
  }
 }
 pet::robot_render(pet::Mood::Idle,80000,true,140,true);assert(image->source->data==test_frames+29*bytes);
 // Completion/alarm cannot get replaced by a generic greeting or restart when attention ends.
 for(auto mood:{pet::Mood::Done,pet::Mood::Alert}){
  unsigned row=mood==pet::Mood::Done?3:5,step=interval[row];
  pet::robot_render(mood,90000,true,0,true);pet::robot_render(mood,90000+step,true,step,true);
  assert(image->source->data==test_frames+(row*4+1)*bytes);
  pet::robot_render(mood,90000+2*step,false,0,true);assert(image->source->data==test_frames+(row*4+2)*bytes);
 }
 for(auto mood:moods)for(unsigned t=0;t<4000;t+=40){
  pet::robot_render(mood,t,true,t,true);
  assert(image->scale==608&&root.w==434&&root.h==327);
  assert(root.y>=44&&root.y+image->y+128*608/256<400);
  assert(image->x>=0&&image->x+128*608/256<=root.w);
 }
 pet::robot_render(pet::Mood::Idle,100000,false,0,false);
 assert(image->scale==384&&root.w==316&&root.h==238);
 assert(root.y+image->y+128*384/256<355);
 std::cout<<"animal: all sequences, loop phases, attention priority and proportional bounds passed\n";
}
