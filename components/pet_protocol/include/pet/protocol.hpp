#pragma once
#include "pet/types.hpp"
#include <optional>
#include <string_view>
namespace pet {
std::optional<Notice> parse_notice(std::string_view,Millis);
std::optional<ExternalTask> parse_task(std::string_view,Millis);
class MessageAssembler {
 std::string buffer_; size_t total_=0;
public:
 std::optional<std::string> feed(size_t offset,size_t total,std::string_view chunk);
 void reset(){buffer_.clear();total_=0;}
};
}
