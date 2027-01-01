"""Run after ./build.sh mac. Test the real Geode event center without launching GD."""
import os
import shlex
import subprocess
from pathlib import Path

here = Path(__file__).resolve().parent
project = here.parents[1]
build = project / "build/mac"
work = project / "build/dispatch-test"
work.mkdir(parents=True, exist_ok=True)
os.chdir(work)
makefile = build / "CMakeFiles/KoreanText.dir/flags.make"
flags = dict(line.strip().split(" = ", 1) for line in makefile.read_text().splitlines() if " = " in line)
base = ["c++", *shlex.split(" ".join(flags[key] for key in ("CXX_FLAGS", "CXX_DEFINES", "CXX_INCLUDES"))),
        "-O1", "-Wl,-dead_strip"]

sdk = project / ".deps"
if (sdk / "6.2.1/sdk/VERSION").is_file(): sdk = sdk / "6.2.1"

def compile_target(*args):
    subprocess.run([*base, *args, build / "_deps/asp2-build/libasp.a",
                    build / "_deps/fmt-build/libfmt.a", "-framework", "Foundation"], check=True)

compile_target("-dynamiclib", "-fvisibility=default", "-include", "Geode/Geode.hpp",
               sdk / "sdk/loader/src/loader/Event.cpp", "-o", "center.dylib")
compile_target("-dynamiclib", here / "module.cpp", "center.dylib", "-o", "provider.dylib")
compile_target(here / "test.cpp", "provider.dylib", "center.dylib", "-o", "test")
subprocess.run(["./test"], check=True)
