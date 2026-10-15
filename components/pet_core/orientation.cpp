#include "pet/orientation.hpp"
#include <algorithm>
#include <cmath>
namespace pet {
Point rotate_point(Point p,Rotation r){switch(r){case Rotation::R90:return {479-p.y,p.x};case Rotation::R180:return {479-p.x,479-p.y};case Rotation::R270:return {p.y,479-p.x};default:return p;}}
Point unrotate_point(Point p,Rotation r){return rotate_point(p,static_cast<Rotation>((4-static_cast<unsigned>(r))%4));}
// BSP initial CO5300 MADCTL is 0xA0 (table index 3), not index 0.
unsigned panel_rotation_index(Rotation r){return (3+static_cast<unsigned>(r))%4;}
std::optional<Rotation> OrientationFilter::update(float x,float y,float z,Millis now){
 if(have_sample_&&(now<last_||now-last_>750))pending_=false;
 have_sample_=true;last_=now;
 float ax=std::fabs(x),ay=std::fabs(y),az=std::fabs(z),norm=x*x+y*y+z*z;
 if(!std::isfinite(norm)||norm<0.5f||norm>1.6f||std::max(ax,ay)<.55f||std::max(ax,ay)<1.35f*std::min(ax,ay)||az>1.5f*std::max(ax,ay)){pending_=false;return {};}
 Rotation desired=ax>ay?(x>0?Rotation::R90:Rotation::R270):(y>0?Rotation::R0:Rotation::R180);
 if(selected_&&desired==current_){pending_=false;return {};}
 if(!pending_||desired!=candidate_){candidate_=desired;since_=now;pending_=true;return {};}
 if(now-since_<500)return {};
 current_=candidate_;pending_=false;selected_=true;return current_;
}
}
