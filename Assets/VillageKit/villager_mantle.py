"""Open wool hood without the solid proxy head; local pivot at the neck."""
from pathlib import Path
import bpy
folder=Path(__file__).resolve().parent
exec((folder/'faces.py').read_text().split('for rogue,name in')[0])
hood=hood.replace('hood,46,13','hood,96,32').replace('.027*max','.011*max')
make('VillageMantle',hood+"""
for row in (.016,.027):
    cord(boot,[hood(i*tau/128,row) for i in range(128)],.001,True)
def neck(a,u):
    fold=.005*sin(19*u+2*sin(a*2+u*4))+.002*folds(a,u)
    return ((.133-.028*u+fold)*sin(a),-.038-(.147-.022*u+fold)*cos(a),1.443+.103*u+.014*sin(3*a+u*7)+.02*(1-cos(a)))
drape(cloth,neck,80,48,None,True)
""",(0,0,1.498))
bpy.ops.wm.save_as_mainfile(filepath=str(folder/'VillageMantle.blend'),compress=True)
