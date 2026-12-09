import json,csv
from pathlib import Path
r=Path(__file__).resolve().parents[1]
ids=['dream','size','decay','pre','damp','chorus','drift','width','mix','tone','low','high','output','depth','bypass']
# Each row is an intentionally authored parameter set in engineering units.
groups={
'Intimate':[
('Moonlit Bedroom',65,72,4.2,24,58,46,32,120,70,0,120,14500,0,35),('Blue Pillow',35,32,1.4,8,70,18,8,105,24,-1,100,9000,0,25),('Soft Curtains',44,48,2.1,16,63,30,17,115,35,-.5,160,11000,0,28),('Window Whisper',28,42,1.8,28,40,22,10,110,28,1,160,15000,0,20),('Warm Lamp',52,48,2.8,12,75,27,18,108,42,-2,90,8500,0,35),('Quiet Hours',22,25,.9,5,80,10,6,95,20,-1.5,130,6500,0,20),('Velvet Sheets',57,55,3.2,18,68,35,22,125,48,-1,110,10500,-1,38),('Midnight Diary',60,60,3.7,30,62,38,25,118,52,-.5,140,12500,-1,40),('Half Asleep',42,35,1.7,5,82,42,37,110,37,-2,150,7000,-1,48),('First Light',37,44,2.2,20,35,20,6,115,32,2,110,17500,0,25)],
'Vocal':[
('Vocal Halo',40,55,2.5,48,46,20,8,116,22,1,220,14000,0,25),('Breath of Blue',55,65,3.8,64,55,32,18,124,32,.5,260,12500,0,30),('Silk Doubles',35,30,1.2,9,55,75,10,135,30,0,180,14500,-1,68),('Long Goodbye',72,80,6.8,75,65,40,28,130,38,-1,260,10000,-1,45),('Angel Whisper',60,68,4.6,45,38,55,12,145,35,2,240,16500,-1,42),('Dark Harmony',51,58,3.1,35,77,42,28,120,27,-2,200,7500,0,38),('Soft Focus Lead',30,38,1.9,32,52,15,7,108,20,0,160,13500,0,20),('Wide Backings',62,68,3.3,18,56,68,20,150,44,0,300,12000,-2,55),('Late Night Radio',44,42,2.4,12,85,40,50,100,33,-3,320,5800,-1,55),('Dream Send',75,82,7.2,62,55,46,25,135,100,0,280,13000,-3,42)],
'Keys & Guitar':[
('Felt Piano',48,62,3.5,19,66,21,12,120,36,-1,90,10500,0,27),('Frozen Chords',79,88,9,35,48,50,32,140,66,1,160,14500,-2,50),('Electric Silk',43,40,2,10,52,70,20,130,42,0,130,14000,-1,56),('Guitar Clouds',66,74,5.2,30,52,62,20,138,52,.5,140,13000,-1,48),('Nylon Moon',37,47,2.4,22,60,25,12,110,29,-1,100,11500,0,24),('Music Box',62,58,4.4,12,40,42,45,126,56,1,250,15500,-1,58),('Rhodes at Dusk',54,55,3.4,16,70,75,36,135,48,-2,120,8500,-1,63),('Slow Arpeggios',70,78,6,42,49,46,25,140,50,0,200,14500,-1,45),('Muted Strings',30,32,1.6,9,73,18,15,103,23,-1,140,8500,0,26),('Glass Keys',52,68,4.1,25,28,34,10,132,42,3,200,18500,-1,32)],
'Ambient':[
('Infinite Window',95,100,20,60,50,56,45,145,88,0,180,14000,-4,65),('Floating City',85,94,12,45,58,65,38,150,75,-.5,220,12000,-3,60),('Silver Fog',82,85,10,20,76,45,32,132,72,-2,130,8000,-2,48),('Deep Ocean',88,94,15,70,90,35,55,115,80,-4,100,5200,-3,58),('Cloud Cathedral',90,100,16,90,36,54,24,145,82,2,260,17000,-4,50),('Soft Aurora',78,86,8.5,32,42,68,48,150,68,1,180,15500,-2,65),('Distant Stars',92,95,18,120,48,34,22,138,73,2,350,18000,-4,40),('Lucid Horizon',70,82,7,40,53,60,20,140,58,0,200,14000,-2,50),('Weightless',87,92,13,16,60,75,60,147,85,-.5,190,11500,-3,75),('Sleep Portal',96,100,20,10,82,60,75,130,100,-3,150,7000,-5,80)],
'Lo-Fi & Motion':[
('Faded Photograph',60,55,3.6,14,84,38,70,110,50,-3,220,6200,-1,72),('Tape Pillow',50,40,2.2,8,78,54,65,118,43,-2,190,8000,-1,75),('Unsteady Moon',65,70,4.5,18,60,55,90,128,55,-1,160,11000,-2,88),('Slow Tide',68,75,5.8,34,64,60,55,138,58,-1,150,10000,-1,65),('Vintage Room',32,35,1.5,10,87,20,38,92,29,-3,180,6500,0,46),('Stereo Mirage',54,58,3.2,12,46,95,34,150,50,.5,200,14500,-2,92),('Sleepwalking',74,78,7.4,28,72,70,78,140,67,-2,200,8500,-3,82),('Dream Pulse',50,52,2.8,24,48,85,45,130,46,1,200,15500,-1,80),('Worn Vinyl',43,37,1.8,5,92,40,62,100,38,-4,280,4800,-1,66),('Blue Drift',80,84,9.5,36,65,62,90,145,75,-1,180,10500,-3,90)]}
rows=[]
for cat,entries in groups.items():
 for name,*v in entries: rows.append({'name':name,'category':cat,'parameters':dict(zip(ids,v+[0]))})
assert len(rows)==50 and all(len(x['parameters'])==15 for x in rows)
(r/'Presets'/'FactoryPresets.json').write_text(json.dumps(rows,indent=2));
(r/'Presets'/'FactoryPresets.h').write_text('#pragma once\n#include "DreamEngine.h"\nstruct FactoryPreset { const char* name; const char* category; dream::Values values; };\ninline constexpr FactoryPreset factoryPresets[] = {\n'+''.join('{"'+x['name']+'","'+x['category']+'",{'+','.join(str(float(v))+'f' for v in x['parameters'].values())+'}},\n' for x in rows)+'};\n')
