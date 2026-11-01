"""Exercise the real component CMake selection without needing ESP-IDF."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
CMAKE=os.environ.get('PET_TEST_CMAKE') or shutil.which('cmake')

@unittest.skipUnless(CMAKE,'Optional CMake selection test')
class CharacterSelectionTests(unittest.TestCase):
    def test_only_selected_renderer_and_asset_are_registered(self):
        for name,source,asset in (('ROBOT','robot.cpp',''),('IMP','imp.cpp','assets/imp_frames.bin'),('GOOSE','animal.cpp','assets/goose_frames.bin'),('MANUL','animal.cpp','assets/manul_frames.bin')):
            with self.subTest(character=name),tempfile.TemporaryDirectory() as tmp:
                root=Path(tmp);(root/'placeholder.cpp').write_text('int value;\n')
                (root/'CMakeLists.txt').write_text(f'''cmake_minimum_required(VERSION 3.16)
project(selection LANGUAGES CXX)
set(CONFIG_PET_CHARACTER_{name} ON)
function(idf_component_register)
 cmake_parse_arguments(ARG "" "" "SRCS;INCLUDE_DIRS;REQUIRES;EMBED_FILES" ${{ARGN}})
 file(WRITE "${{CMAKE_BINARY_DIR}}/selection.txt" "${{ARG_SRCS}}\\n${{ARG_EMBED_FILES}}")
 add_library(probe STATIC placeholder.cpp)
 set(COMPONENT_LIB probe PARENT_SCOPE)
endfunction()
include("{ROOT}/components/pet_ui/CMakeLists.txt")
''')
                result=subprocess.run([str(CMAKE),'-S',str(root),'-B',str(root/'build')],capture_output=True,text=True)
                self.assertEqual(result.returncode,0,result.stdout+result.stderr)
                self.assertEqual((root/'build/selection.txt').read_text(),f'ui.cpp;status.cpp;{source};fonts/pet_font.c\n{asset}')
