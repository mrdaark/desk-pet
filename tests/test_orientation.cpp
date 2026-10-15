#include "pet/orientation.hpp"
#include <cassert>
#include <cmath>
#include <limits>
#include <iostream>
using namespace pet;
int main(){
 OrientationFilter initial;assert(!initial.update(0,1,0,0));assert(initial.update(0,1,0,500)==Rotation::R0);
 OrientationFilter f;
 assert(!f.update(1,0,0,0));assert(!f.update(1,0,0,499));
 assert(f.update(1,0,0,500)==Rotation::R90);assert(!f.update(1,0,0,600));
 assert(!f.update(0,-1,0,700));assert(f.update(0,-1,0,1200)==Rotation::R180);
 assert(!f.update(-1,0,0,1300));assert(f.update(-1,0,0,1800)==Rotation::R270);
 assert(!f.update(0,1,0,1900));assert(f.update(0,1,0,2400)==Rotation::R0);
 assert(!f.update(1,0,0,2500));assert(!f.update(0,0,1,2800));
 assert(!f.update(1,0,0,3100));assert(f.update(1,0,0,3600)==Rotation::R90);
 // Diagonals, lying flat, freefall, motion and invalid samples cancel stability.
 for(auto sample: {Accel{.7f,.7f,0},Accel{0,0,1},Accel{0,0,-1},Accel{0,0,0},Accel{2,0,0},Accel{NAN,0,0}}){
  assert(!f.update(sample.x,sample.y,sample.z,4000));
 }
 OrientationFilter interrupted;interrupted.update(1,0,0,0);interrupted.cancel();
 assert(!interrupted.update(1,0,0,1000));assert(interrupted.update(1,0,0,1500)==Rotation::R90);
 OrientationFilter gap;gap.update(1,0,0,0);assert(!gap.update(1,0,0,1000));assert(gap.update(1,0,0,1500)==Rotation::R90);
 OrientationFilter wide;auto base=uint64_t(1)<<40;wide.update(-1,0,0,base);assert(wide.update(-1,0,0,base+500)==Rotation::R270);
 for(auto r:{Rotation::R0,Rotation::R90,Rotation::R180,Rotation::R270})for(auto p:{Point{0,0},Point{479,0},Point{0,479},Point{479,479},Point{123,321}}){
  auto physical=rotate_point(p,r);assert(unrotate_point(physical,r)==p);
 }
 assert(panel_rotation_index(Rotation::R0)==3);assert(panel_rotation_index(Rotation::R90)==0);
 assert(panel_rotation_index(Rotation::R180)==1);assert(panel_rotation_index(Rotation::R270)==2);
 std::cout<<"orientation: four rotations, stability, invalid samples and touch mapping passed\n";
}
