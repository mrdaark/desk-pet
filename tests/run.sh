#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p .test-build
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -g -Icomponents/pet_core/include tests/test_core.cpp components/pet_core/*.cpp -o .test-build/test_core
.test-build/test_core
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Itests/board_stubs -Icomponents/pet_core/include -Icomponents/pet_board/include tests/test_board.cpp components/pet_board/board.cpp components/pet_core/orientation.cpp -o .test-build/test_board
.test-build/test_board
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Icomponents/pet_core/include tests/test_orientation.cpp components/pet_core/orientation.cpp -o .test-build/test_orientation
.test-build/test_orientation
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Itests/board_stubs -Icomponents/pet_core/include -Icomponents/pet_board/include tests/test_imu.cpp components/pet_board/imu.cpp -o .test-build/test_imu
.test-build/test_imu
if [ -f tests/test_protocol.cpp ]; then
  gcc -std=c99 -Wall -Wextra -Werror -DCJSON_NESTING_LIMIT=16 -c components/pet_protocol/vendor/cJSON.c -o .test-build/cJSON.o
  g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Icomponents/pet_core/include -Icomponents/pet_protocol/include -Icomponents/pet_protocol/vendor tests/test_protocol.cpp components/pet_protocol/protocol.cpp .test-build/cJSON.o -o .test-build/test_protocol
  .test-build/test_protocol
fi
if [ -f tests/test_tools.py ]; then python3 -m unittest discover -s tests -p 'test_tools.py'; fi
