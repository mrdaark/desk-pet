#include "pet/protocol.hpp"
#include <cassert>
#include <iostream>
using namespace pet;
int main(){
 auto n=parse_notice(R"({"id":"a","type":"done","title":"Готово","message":"тест"})",10);
 assert(n&&n->expires_at==300010&&n->title=="Готово");
 assert(!parse_notice(R"({"id":"a","type":"done","title":"x","ttl_seconds":-1})",0));
 assert(!parse_notice(R"({"id":"a","type":"done","title":"x","ttl_seconds":1e99})",0));
 assert(!parse_notice(R"({"id":"a","type":"done","title":"x","ttl_seconds":0.5})",0));
 assert(!parse_notice(R"({"id":"a","type":"unknown","title":"x"})",0));
 assert(!parse_notice(R"({"id":"","type":"info","title":"x"})",0));
 assert(!parse_notice(R"({"id":"a","type":"info","title":"x"}) tail",0));
 assert(!parse_notice(R"({"id":"a","type":"info","title":"x\u0000y"})",0));
 assert(!parse_notice(R"({"id":"a","id":"b","type":"info","title":"x"})",0));
 std::string deep="{\"id\":\"a\",\"type\":\"info\",\"title\":\"x\",\"extra\":"+std::string(32,'[')+"0"+std::string(32,']')+"}";
 assert(!parse_notice(deep,0));
 assert(!parse_notice(std::string(2049,'x'),0));
 std::string title;for(int i=0;i<64;i++)title+="я";
 assert(parse_notice("{\"id\":\"a\",\"type\":\"info\",\"title\":\""+title+"\"}",0));
 assert(!parse_notice("{\"id\":\"a\",\"type\":\"info\",\"title\":\""+title+"я\"}",0));
 assert(!parse_notice("{\"id\":\"a\",\"type\":\"info\",\"title\":\""+std::string(1,char(0xff))+"\"}",0));
 auto t=parse_task(R"({"id":"j","state":"working","title":"Build"})",99);assert(t&&t->updated_at==99);
 assert(!parse_task(R"({"id":"j","state":false,"title":"Build"})",0));
 assert(!parse_task(R"({"id":"j","state":"magic","title":"Build"})",0));
 MessageAssembler a;assert(!a.feed(0,6,"abc"));assert(a.feed(3,6,"def")=="abcdef");
 assert(!a.feed(0,3000,"x"));assert(!a.feed(0,6,"abc"));assert(!a.feed(4,6,"ef"));
 assert(a.feed(0,3,"new")=="new");assert(!a.feed(0,4,"ab"));a.reset();assert(!a.feed(2,4,"cd"));
 std::cout<<"protocol: validation and fragment scenarios passed\n";
}
