import pandas as pd
from demoparser2 import DemoParser
p = DemoParser('demos/spirit-vs-falcons-m3-dust2.dem')
df = p.parse_ticks(['m_bSpottedByMask'])
df['spotted_bool'] = df['m_bSpottedByMask'].astype(str).str.lower() != "0"
df = df.sort_values(by=['name', 'tick'])
df['prev_spotted'] = df.groupby('name')['spotted_bool'].shift(1)
flips = df[(df['spotted_bool'] == True) & (df['prev_spotted'] == False)]
print("Total flips:", len(flips))
print(df['spotted_bool'].value_counts())
