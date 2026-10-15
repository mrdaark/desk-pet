#pragma once
#include "pet/types.hpp"
#include <optional>
namespace pet {
enum class Rotation : uint8_t {R0=0,R90=1,R180=2,R270=3};
struct Accel {float x,y,z;};
struct Point {int x,y;bool operator==(const Point& p)const{return x==p.x&&y==p.y;}};
Point rotate_point(Point p,Rotation r);
Point unrotate_point(Point p,Rotation r);
unsigned panel_rotation_index(Rotation r);
class OrientationFilter {
 Rotation current_=Rotation::R0,candidate_=Rotation::R0;
 bool pending_=false,have_sample_=false,selected_=false;Millis since_=0,last_=0;
public:
 std::optional<Rotation> update(float x,float y,float z,Millis now);
 void cancel(){pending_=false;have_sample_=false;}
};
}
