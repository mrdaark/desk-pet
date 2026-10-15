#pragma once
#include "pet/types.hpp"
namespace pet {
struct NetworkEvent {
 enum class Kind { Notice,Task,Connection } kind=Kind::Connection;
 pet::Notice notice; ExternalTask task; bool wifi=false,mqtt=false;
};
bool network_start(void (*sink)(const NetworkEvent&));
}
