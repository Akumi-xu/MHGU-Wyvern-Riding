"""Build the legacy local pair or selected standalone dual-target Runtime mods."""
from pathlib import Path
import os,shutil,sys,subprocess,json,tomllib
here=Path(__file__).resolve().parent
root=here.parents[2]
run=Path(sys.argv[1]).resolve()
assert run.parent==root/'02_build/latest/runs' and (run/'.mhgu-task').is_file()
meta={}
options = {'--ride':'rathian_ride'}
flags = sys.argv[3:]
if flags != ['--ride']: raise ValueError('Expected --ride')
names = [options[flags[0]]]
monsters = {'monster_hide', 'monster_teleport'}
if monsters.intersection(names):
 for unit in ('monster_target.rs', 'monster_hotkeys.rs'):
  shutil.copyfile(here.parent/unit,run/'mixed/_shared'/unit)
for name in names:
 src=root/'01_plugins'/name
 if name in ('free_transmog','rathian_ride'):
  assets=root/'02_build/制作资料/Runtime批量移植/inputs'/name/'romfs/nativeNX'
  nx=run/'mixed-inputs'/name/'romfs/nativeNX'
  shutil.copytree(assets/'arc',nx/'arc',dirs_exist_ok=True)
  if name=='rathian_ride':
   work=run/'mixed'/name
   subprocess.run([sys.executable,'-B',src/'build.py',run],check=True)
   (nx/'plugins').mkdir(exist_ok=True)
   shutil.copyfile(work/'rathian_ride.nro',nx/'plugins/rathian_ride.nro')
   shutil.copyfile(assets/'plugins/rathian_ride.ini',nx/'plugins/rathian_ride.ini')
   meta[name]={'version':'1.0'}
   continue
(run/'mixed-inputs/sources.json').write_text(json.dumps(meta))
targets=['Windows','Android'] if flags else ['Windows']
subprocess.run([sys.executable,'-B',here/'build.py',run,sys.argv[2],*targets,'--mixed'],check=True)

