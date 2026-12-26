"""Check the actual inline C distance calculation using Cortex-M3 code generation."""
from pathlib import Path
import re
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
compiler = r"D:/STM32peitaoruanjian/Keil5/ARM/ARMCLANG/bin/armclang.exe"
vectors = [(5824, 2000, 100), (17471, 2000, 300), (6000, -1000, 98),
           (6000, 0, 99), (25000, 12500, 509), (0, 2000, 0)]
code = """#include <stdint.h>
#ifdef TEST_PLACEHOLDER
static inline uint16_t V2_DistanceCm(uint16_t tof_us,int16_t temperature_centi)
{ (void)tof_us; (void)temperature_centi; return 0; }
#else
#include "v2_distance.h"
#endif
"""
for index, (tof, temperature, expected) in enumerate(vectors):
    code += f"int check_{index}(void){{return V2_DistanceCm({tof},{temperature})=={expected};}}\n"
command = [compiler, "--target=arm-arm-none-eabi", "-mcpu=cortex-m3", "-mthumb",
           "-O2", "-Wall", "-Wextra", "-Werror", "-S", "-x", "c",
           "-I", str(root / "Core" / "Inc"), "-", "-o", "-"]
if "--placeholder" in sys.argv:
    command.insert(1, "-DTEST_PLACEHOLDER")
out = subprocess.run(command, input=code, capture_output=True, text=True, check=True)
failed = []
for index in range(len(vectors)):
    label = re.search(rf"^check_{index}:.*?\bbx\s+lr", out.stdout, flags=re.M | re.S)
    if not label or not re.search(r"\bmov(?:s|w)?\s+r0,\s*#1\b", label[0]):
        failed.append(vectors[index])
print(f"Verified {len(vectors)-len(failed)}/{len(vectors)} distance vectors in ARM code generation")
if failed:
    print("Unexpected results:", failed)
    sys.exit(1)
