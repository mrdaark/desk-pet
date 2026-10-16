"""Exercise component CMake env regeneration without requiring ESP-IDF."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
CMAKE = os.environ.get('PET_TEST_CMAKE') or shutil.which('cmake')


@unittest.skipUnless(CMAKE and shutil.which('make'), 'Optional CMake/make smoke test')
class OtaBuildEnvTests(unittest.TestCase):
    def test_env_creation_edit_and_removal_update_build_token(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root/'tools').mkdir()
            shutil.copyfile(ROOT/'tools/ota_env.py', root/'tools/ota_env.py')
            (root/'token.cpp').write_text('''#include "sdkconfig.h"
#ifdef PET_OTA_ENV_FILE
#include "pet_ota_env.h"
#else
#define PET_OTA_BUILD_TOKEN CONFIG_PET_OTA_TOKEN
#endif
const char* token(){return PET_OTA_BUILD_TOKEN;}
''')
            (root/'main.cpp').write_text('#include <cstdio>\n#include <cstring>\nconst char* token();\nint main(){std::printf("%zu",std::strlen(token()));}\n')
            (root/'CMakeLists.txt').write_text(f'''cmake_minimum_required(VERSION 3.16)
project(ota_env_smoke LANGUAGES CXX)
set(CONFIG_PET_OTA_ENABLE ON)
function(idf_component_register)
  add_library(ota_token STATIC "${{CMAKE_SOURCE_DIR}}/token.cpp")
  target_include_directories(ota_token PRIVATE "{ROOT}/tests/ota_stubs")
  set(COMPONENT_LIB ota_token PARENT_SCOPE)
endfunction()
function(idf_build_get_property output property)
  if(property STREQUAL "PROJECT_DIR")
    set(${{output}} "${{CMAKE_SOURCE_DIR}}" PARENT_SCOPE)
  elseif(property STREQUAL "PYTHON")
    set(${{output}} "{sys.executable}" PARENT_SCOPE)
  endif()
endfunction()
include("{ROOT}/components/pet_ota/CMakeLists.txt")
add_executable(probe main.cpp)
target_link_libraries(probe PRIVATE ota_token)
''')
            build = root/'build'
            def run(*args, success=True):
                result = subprocess.run([str(CMAKE), *map(str, args)], capture_output=True, text=True)
                if success:
                    self.assertEqual(result.returncode, 0, result.stdout+result.stderr)
                else:
                    self.assertNotEqual(result.returncode, 0)
                return result
            def length():
                run('--build', build)
                return subprocess.check_output([str(build/'probe')], text=True)
            run('-S', root, '-B', build, '-G', 'Unix Makefiles')
            self.assertEqual(length(), '32')
            (root/'.env').write_text('PET_OTA_TOKEN='+'a'*64+'\n')
            self.assertEqual(length(), '64')
            (root/'.env').write_text('PET_OTA_TOKEN='+'b'*48+'\n')
            self.assertEqual(length(), '48')
            (root/'.env').write_text('PET_OTA_TOKEN=short\n')
            run('--build', build, success=False)
            (root/'.env').unlink()
            self.assertEqual(length(), '32')
