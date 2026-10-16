#include "pet/display_text.hpp"
#include <cassert>
#include <iostream>
int main(){
 using pet::display_text;
 assert(display_text("Кнопка «все» и “готово”") == "Кнопка \"все\" и \"готово\"");
 assert(display_text("‘test’ „тест‟") == "'test' \"тест\"");
 assert(display_text("a\u00a0b\u202fc\u2009d\u2007e") == "a b c d e");
 assert(display_text("Готово — тест… • пункт") == "Готово - тест... * пункт");
 assert(display_text("ASCII 123 Ёжик\nВсё\tOK") == "ASCII 123 Ёжик\nВсё OK");
 assert(display_text("你好") == "你好"); // Do not corrupt other UTF-8 text.
 assert(display_text("").empty());
 std::cout<<"display text: typography and Unicode spaces passed\n";
}
