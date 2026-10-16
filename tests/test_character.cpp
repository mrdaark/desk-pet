#include "pet/robot.hpp"
#include <cassert>
#include <iostream>
#ifdef PET_TEST_IMP
// Test the actual renderer with a correctly sized stand-in for the linker asset.
extern const uint8_t imp_test_data[80*104*4*32] asm("_binary_imp_frames_bin_start")={0};
#endif
int main(){
 lv_obj_t root;root.w=316;root.h=238;
 pet::robot_init(&root);assert(!root.children.empty());
 const pet::Mood moods[]={pet::Mood::Idle,pet::Mood::Working,pet::Mood::Waiting,pet::Mood::Done,pet::Mood::Happy,pet::Mood::Alert,pet::Mood::Sleep};
#ifdef PET_TEST_IMP
 auto* image=root.children[0];const unsigned expected[]={0,1,2,3,4,5,6};
 for(unsigned i=0;i<7;i++){
  pet::robot_render(moods[i],1000);
  assert(image->source&&image->source->header.magic==LV_IMAGE_HEADER_MAGIC);
  assert(image->source->header.w==80&&image->source->header.h==104);
  assert(image->source->header.stride==320&&image->source->data_size==80*104*4);
  assert(image->source->data==imp_test_data+expected[i]*4*80*104*4);
 }
 pet::robot_render(pet::Mood::Working,2000);
 for(unsigned phase=0;phase<4;phase++){
  pet::robot_render(pet::Mood::Working,2000+phase*120);
  assert(image->source->data==imp_test_data+(4+phase)*80*104*4);
 }
 pet::robot_render(pet::Mood::Working,2480);
 assert(image->source->data==imp_test_data+4*80*104*4);
 pet::robot_render(pet::Mood::Idle,3000);
 pet::robot_render(pet::Mood::Idle,5599);assert(image->source->data==imp_test_data);
 pet::robot_render(pet::Mood::Idle,5600);assert(image->source->data==imp_test_data+80*104*4);
 pet::robot_render(pet::Mood::Idle,5700);assert(image->source->data==imp_test_data+2*80*104*4);
 pet::robot_render(pet::Mood::Idle,5800);assert(image->source->data==imp_test_data+3*80*104*4);
 pet::robot_render(pet::Mood::Idle,5900);assert(image->source->data==imp_test_data);
 pet::robot_render(pet::Mood::Idle,1000,true,100);
 assert(image->source->data==imp_test_data+28*80*104*4);
 pet::robot_render(pet::Mood::Idle,1000,true,120);
 assert(image->source->data==imp_test_data+29*80*104*4);
 pet::robot_render(pet::Mood::Idle,1001,false,0);
 assert(image->source->data==imp_test_data);
 // Urgent notices must keep their frightened alert pose even during attention.
 pet::robot_render(pet::Mood::Alert,6000,true,0);
 for(unsigned phase=0;phase<4;phase++){
  pet::robot_render(pet::Mood::Alert,6000+phase*180,true,phase*180);
  assert(image->source->data==imp_test_data+(20+phase)*80*104*4);
 }
 pet::robot_render(pet::Mood::Alert,6720,false,0);
 assert(image->source->data==imp_test_data+20*80*104*4);
 // Completion celebrates immediately and keeps its clock after attention ends.
 pet::robot_render(pet::Mood::Done,7000,true,0);
 for(unsigned phase=0;phase<4;phase++){
  pet::robot_render(pet::Mood::Done,7000+phase*120,true,phase*120);
  assert(image->source->data==imp_test_data+(12+phase)*80*104*4);
 }
 pet::robot_render(pet::Mood::Done,11000,false,0);
 assert(image->source->data==imp_test_data+13*80*104*4);
#endif
 for(auto mood:moods)for(unsigned t=0;t<4000;t+=40){
  pet::robot_render(mood,t,true,t);
  assert(root.x>=75&&root.x<=90&&root.y>=99&&root.y<=116);
  assert(root.y+root.h<355); // Preview begins at screen y=355.
 }
 // Hidden controls leave a larger, proportional stage with clear status/text bands.
 for(auto mood:moods)for(unsigned t=0;t<4000;t+=40){
  pet::robot_render(mood,t,true,t,true);
  assert(root.x>=19&&root.x<=27&&root.y>=44&&root.y<=61);
#ifdef PET_TEST_IMP
  assert(image->scale==768&&root.w==434&&root.h==327);
  assert(root.y+root.h<400);
  assert(image->x>=95&&image->x<=99);
#else
  assert(root.scale_x==352&&root.scale_y==352);
  assert(root.y+root.h*352/256<400);
#endif
 }
 pet::robot_render(pet::Mood::Idle,5000,false,0,false);
 assert(root.x>=78&&root.x<=86&&root.y>=110&&root.y<=116);
#ifdef PET_TEST_IMP
 assert(image->scale==512&&root.w==316&&root.h==238);
#else
 assert(root.scale_x==256&&root.scale_y==256);
#endif
 std::cout<<"character: renderer states and attention bounds passed\n";
}
