from pathlib import Path as P
import zipfile,subprocess as sp,os
base=P('Portable');dirs=set();lines=[]
with zipfile.ZipFile('MatrixStudio-Portable.zip','w',zipfile.ZIP_DEFLATED,compresslevel=5) as z:
 for f in base.rglob('*'):
  if not f.is_file() or f.name=='icon.o' or f.relative_to(base).parts[0] in ('TestOutput','Data'):continue
  z.write(f,P('MatrixStudio')/f.relative_to(base))
  if f.name=='portable.ini':continue
  lines.append('Delete "$INSTDIR\\'+str(f.relative_to(base))+'"')
  for parent in f.relative_to(base).parents:
   if str(parent)!='.':dirs.add(str(parent))
lines+=['RMDir "$INSTDIR\\'+d+'"' for d in sorted(dirs,key=len,reverse=True)]
P('uninstall-files.nsh').write_text('\n'.join(lines),encoding='utf-8-sig');import shutil
sdk=P(os.environ.get('MATRIX_SDK',P(shutil.which('g++')).parent.parent));os.environ['NSISDIR']=str(sdk/'share/nsis');sp.check_call([sdk/'bin/makensis.exe','/V2','/INPUTCHARSET','UTF8','setup.nsi'])
with zipfile.ZipFile('MatrixStudio-Portable.zip') as z:assert z.testzip()==None
