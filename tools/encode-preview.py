"""Encode RGB565 frames from the firmware renderer."""
import sys
from PIL import Image

frames = []
while data := sys.stdin.buffer.read(480 * 480 * 2):
    frames.append(Image.frombytes('RGB', (480,480), data, 'raw', 'BGR;16'))
assert len(frames) == 69
frames[25].save('build/peak.png')
frames[0].save('home-set.gif', save_all=True, append_images=frames[1:], duration=40, loop=0)
