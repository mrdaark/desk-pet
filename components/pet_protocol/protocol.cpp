#include "pet/protocol.hpp"
#include "cJSON.h"
#include <cmath>
#include <memory>
#include <cstring>
#include <limits>
namespace pet {
namespace {
bool utf8(std::string_view s,size_t limit){
 size_t count=0;for(size_t i=0;i<s.size();){uint32_t cp;unsigned char c=s[i++];size_t extra;
 if(c<0x80){if(c==0)return false;cp=c;extra=0;}
 else if(c>=0xc2&&c<=0xdf){cp=c&31;extra=1;}
 else if(c>=0xe0&&c<=0xef){cp=c&15;extra=2;}
 else if(c>=0xf0&&c<=0xf4){cp=c&7;extra=3;}else return false;
 if(i+extra>s.size())return false;
 for(size_t k=0;k<extra;k++){unsigned char b=s[i++];if((b&0xc0)!=0x80)return false;cp=(cp<<6)|(b&63);}
 if((extra==1&&cp<0x80)||(extra==2&&cp<0x800)||(extra==3&&cp<0x10000)||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return false;
 if(++count>limit)return false;
 }return true;
}
using Json=std::unique_ptr<cJSON,decltype(&cJSON_Delete)>;
Json object(std::string_view input){
 if(input.empty()||input.size()>2048||!utf8(input,2048)||input.find("\\u0000")!=std::string_view::npos)return {nullptr,cJSON_Delete};
 std::string s(input);const char* end=nullptr;Json root(cJSON_ParseWithLengthOpts(s.c_str(),s.size()+1,&end,true),cJSON_Delete);
 if(!root||!cJSON_IsObject(root.get()))return {nullptr,cJSON_Delete};
 for(auto* a=root->child;a;a=a->next)for(auto* b=a->next;b;b=b->next)if(std::strcmp(a->string,b->string)==0)return {nullptr,cJSON_Delete};
 return root;
}
std::optional<std::string> str(cJSON* root,const char* key,size_t max,bool optional=false){
 auto* v=cJSON_GetObjectItemCaseSensitive(root,key);if(!v&&optional)return std::string();
 if(!cJSON_IsString(v)||!v->valuestring||!utf8(v->valuestring,max))return {};
 return std::string(v->valuestring);
}
std::optional<std::string> id(cJSON* r){auto s=str(r,"id",64);if(!s||s->empty())return {};for(unsigned char c:*s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c==':'))return {};return s;}
}
std::optional<Notice> parse_notice(std::string_view input,Millis n){
 auto r=object(input);if(!r)return {};auto i=id(r.get()),t=str(r.get(),"type",16),title=str(r.get(),"title",64),msg=str(r.get(),"message",256,true);
 if(!i||!t||!title||title->empty()||!msg)return {};
 EventType type;if(*t=="info")type=EventType::Info;else if(*t=="done")type=EventType::Done;else if(*t=="alert")type=EventType::Alert;else return {};
 uint32_t ttl=300;auto* v=cJSON_GetObjectItemCaseSensitive(r.get(),"ttl_seconds");if(v){if(!cJSON_IsNumber(v)||!std::isfinite(v->valuedouble)||v->valuedouble<1||v->valuedouble>86400||std::floor(v->valuedouble)!=v->valuedouble)return {};ttl=static_cast<uint32_t>(v->valuedouble);}
 if(n>std::numeric_limits<Millis>::max()-Millis(ttl)*1000)return {};
 return Notice{*i,type,*title,*msg,n+Millis(ttl)*1000,true};
}
std::optional<ExternalTask> parse_task(std::string_view input,Millis n){
 auto r=object(input);if(!r)return {};auto i=id(r.get()),s=str(r.get(),"state",16),title=str(r.get(),"title",64);if(!i||!s||!title)return {};
 TaskState state;if(*s=="idle")state=TaskState::Idle;else if(*s=="working")state=TaskState::Working;else if(*s=="waiting")state=TaskState::Waiting;else if(*s=="done")state=TaskState::Done;else if(*s=="error")state=TaskState::Error;else return {};
 return ExternalTask{*i,state,*title,n};
}
std::optional<std::string> MessageAssembler::feed(size_t offset,size_t total,std::string_view chunk){
 if(!total||total>2048||offset>total||chunk.size()>total-offset){reset();return {};}
 if(offset==0){reset();total_=total;buffer_.reserve(total);}
 if(total!=total_||offset!=buffer_.size()){reset();return {};}
 buffer_.append(chunk);if(buffer_.size()==total_){std::string done=std::move(buffer_);reset();return done;}return {};
}
}
