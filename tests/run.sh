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
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Itests/board_stubs -Icomponents/pet_core/include -Icomponents/pet_board/include tests/test_power.cpp components/pet_board/power.cpp -o .test-build/test_power
.test-build/test_power
if [ -f tests/test_protocol.cpp ]; then
  gcc -std=c99 -Wall -Wextra -Werror -DCJSON_NESTING_LIMIT=16 -c components/pet_protocol/vendor/cJSON.c -o .test-build/cJSON.o
  g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Icomponents/pet_core/include -Icomponents/pet_protocol/include -Icomponents/pet_protocol/vendor tests/test_protocol.cpp components/pet_protocol/protocol.cpp .test-build/cJSON.o -o .test-build/test_protocol
  .test-build/test_protocol
fi
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Itests/character_stubs -Icomponents/pet_core/include -Icomponents/pet_ui/include tests/test_character.cpp components/pet_ui/robot.cpp -o .test-build/test_character_robot
.test-build/test_character_robot
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -DPET_TEST_IMP -Itests/character_stubs -Icomponents/pet_core/include -Icomponents/pet_ui/include tests/test_character.cpp components/pet_ui/imp.cpp -o .test-build/test_character_imp
.test-build/test_character_imp
for animal in GOOSE MANUL; do
  g++ -std=c++17 -Wall -Wextra -Werror -pedantic -DCONFIG_PET_CHARACTER_${animal}=1 -Itests/character_stubs -Icomponents/pet_core/include -Icomponents/pet_ui/include tests/test_animal.cpp components/pet_ui/animal.cpp -o .test-build/test_animal
  .test-build/test_animal
done
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Icomponents/pet_ui/include tests/test_display_text.cpp -o .test-build/test_display_text
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Itests/character_stubs -Icomponents/pet_core/include -Icomponents/pet_ui/include tests/test_status.cpp components/pet_ui/status.cpp -o .test-build/test_status
.test-build/test_status
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Itests/character_stubs -Icomponents/pet_core/include -Icomponents/pet_ui/include tests/test_ui.cpp components/pet_ui/ui.cpp components/pet_ui/status.cpp -o .test-build/test_ui
.test-build/test_ui
.test-build/test_display_text
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Itests/ota_stubs -Icomponents/pet_ota/include tests/test_ota.cpp components/pet_ota/ota.cpp -o .test-build/test_ota
.test-build/test_ota
for ota_token in '""' '"short"'; do
  g++ -std=c++17 -Wall -Wextra -Werror -pedantic -DCONFIG_PET_OTA_TOKEN="$ota_token" -Itests/ota_stubs -Icomponents/pet_ota/include tests/test_ota.cpp components/pet_ota/ota.cpp -o .test-build/test_ota_token
  .test-build/test_ota_token
done
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -DCONFIG_PET_OTA_ENABLE=0 -Itests/ota_stubs -Icomponents/pet_ota/include tests/test_ota.cpp components/pet_ota/ota.cpp -o .test-build/test_ota_disabled
.test-build/test_ota_disabled
mkdir -p .test-build/ota-env
python3 -c 'from pathlib import Path; Path(".test-build/ota-env/settings.env").write_text("PET_OTA_TOKEN="+"d"*64+"\n")'
python3 tools/ota_env.py --env .test-build/ota-env/settings.env --header .test-build/ota-env/pet_ota_env.h
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -DPET_OTA_ENV_FILE=1 -DCONFIG_PET_OTA_TOKEN='"short"' -I.test-build/ota-env -Itests/ota_stubs -Icomponents/pet_ota/include tests/test_ota.cpp components/pet_ota/ota.cpp -o .test-build/test_ota_env
.test-build/test_ota_env
if [ -f tests/test_tools.py ]; then python3 -m unittest discover -s tests -p 'test_*.py'; fi
