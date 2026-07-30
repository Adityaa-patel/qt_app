import time
from demoparser2 import DemoParser
t = time.time()
p = DemoParser('demos/spirit-vs-falcons-m3-dust2.dem')
df = p.parse_ticks(['m_bSpotted', 'X', 'Y', 'health', 'flash_duration'])
print(f"Time: {time.time() - t}s, shape: {df.shape}")
