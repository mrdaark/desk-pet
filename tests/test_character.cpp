#include "pet/robot.hpp"
#include <cassert>
#include <iostream>
#ifdef PET_TEST_IMP
// Test the actual renderer with a correctly sized stand-in for the linker asset.
extern const uint8_t imp_test_data[80*104*4*8] asm("_binary_imp_frames_bin_start")={0};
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
  assert(image->source->data==imp_test_data+expected[i]*80*104*4);
 }
 pet::robot_render(pet::Mood::Idle,1000,true,100);
 assert(image->source->data==imp_test_data+7*80*104*4);
 pet::robot_render(pet::Mood::Idle,1001,false,0);
 assert(image->source->data==imp_test_data);
#endif
 for(auto mood:moods)for(unsigned t=0;t<4000;t+=40){
  pet::robot_render(mood,t,true,t);
  assert(root.x>=75&&root.x<=90&&root.y>=99&&root.y<=116);
  assert(root.y+root.h<355); // Preview begins at screen y=355.
 }
 std::cout<<"character: renderer states and attention bounds passed\n";
}
