"""Compare calibration code against an unmodified M5StackChan 1.0.1 tree."""
from pathlib import Path
import sys
import re

source = Path(sys.argv[1]) / 'src'
local = Path('vendor/M5StackChan/src')
def code(path):
    # Compare code independently of translated comments.
    return re.sub(r'//[^\n]*|/\*.*?\*/', '', path.read_text(), flags=re.S).split()

for file in ('utils/motion/motion.cpp','utils/settings/settings.cpp','drivers/SCServo_lib/src/SCSCL.cpp'):
    assert code(source/file) == code(local/file), file

def section(root, start, end):
    text = (root/'M5StackChan.cpp').read_text()
    a = text.index(start)
    return text[a:text.index(end,a)]

for start,end in [('void setCurrentAngleAsZero()', 'void rotate('),
                  ('void get_zero_pos_from_nvs()', 'void set_angle_impl('),
                  ('ServoConfig_t yaw_servo_config;', 'Motion.init(')]:
    assert section(source,start,end) == section(local,start,end), start
print('BSP calibration, positions, settings and zero loading match the installed library.')
