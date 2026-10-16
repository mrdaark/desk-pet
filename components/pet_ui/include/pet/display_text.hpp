#pragma once
#include <string>
#include <string_view>

namespace pet {
// pet_font contains ASCII and Russian letters. Normalize common typography
// at the presentation boundary, preserving the original message in the model.
inline std::string display_text(std::string_view input){
 struct Replacement { std::string_view from,to; };
 static constexpr Replacement replacements[]={
  {"«","\""},{"»","\""},{"“","\""},{"”","\""},{"„","\""},{"‟","\""},
  {"‘","'"},{"’","'"},{"‚","'"},{"‛","'"},
  {"‐","-"},{"‑","-"},{"‒","-"},{"–","-"},{"—","-"},{"―","-"},{"−","-"},
  {"…","..."},{"•","*"},
  {"\u00a0"," "},{"\u1680"," "},{"\u2000"," "},{"\u2001"," "},
  {"\u2002"," "},{"\u2003"," "},{"\u2004"," "},{"\u2005"," "},
  {"\u2006"," "},{"\u2007"," "},{"\u2008"," "},{"\u2009"," "},
  {"\u200a"," "},{"\u202f"," "},{"\u205f"," "},{"\u3000"," "},{"\t"," "},
  {"\u2028","\n"},{"\u2029","\n"},
  {"\u200b",""},{"\u2060",""},{"\ufeff",""}
 };
 std::string output;output.reserve(input.size());
 while(!input.empty()){
  bool replaced=false;
  for(const auto& r:replacements){
   if(input.substr(0,r.from.size())==r.from){
    output.append(r.to);input.remove_prefix(r.from.size());replaced=true;break;
   }
  }
  if(!replaced){output+=input.front();input.remove_prefix(1);}
 }
 return output;
}
}
