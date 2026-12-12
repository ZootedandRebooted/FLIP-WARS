# SPDX-License-Identifier: GPL-3.0-only
"""Rebuild the authored 16-pixel collision tile layer for street.png."""
from pathlib import Path
def street(x,y):
    # Sidewalks and intersection, with a perspective taper under the elevated track.
    path=(448<=y<624 and 976-(y-384)*1.15<x<1104+(y-384)*1.18)
    path|=320<x<725 and 566<=y<640
    path|=110<x<1300 and 624<=y<688
    path|=550<x<1128 and 677<=y<920
    path|=265<x<1072 and 886<=y<920
    path|=1270<x<1340 and 536<=y<570
    for l,t,r,b in [(665,550,740,588),(758,478,807,534),(1175,451,1245,505),
                     (1225,474,1290,531),(979,795,1041,857),(1071,792,1150,908),
                     (521,786,591,876),(443,845,482,890)]:
        if l<=x<=r and t<=y<=b: return False
    return path
rows=[]
for j in range(59):
    rows.append(''.join('@' if (i,j)==(48,52) else '.' if street(16*i+8,16*j+8) else '#' for i in range(105)))
Path('content/street.map').write_text(''.join(line+'\n' for line in rows))
