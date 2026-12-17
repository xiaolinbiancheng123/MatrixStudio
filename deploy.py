import pathlib as p,subprocess as sp,shutil,re,os
P=p.Path;d=P('Portable');g=P(shutil.which('g++')).parent;s=P(os.environ.get('MATRIX_SDK',g.parent))
files=[d/'MatrixStudio.exe'] if (d/'MatrixStudio.exe').exists() else [s/'bin'/x for x in ['Qt6Core.dll','Qt6Gui.dll','Qt6Widgets.dll','Qt6Multimedia.dll','libZXing.dll','libzint.dll']]
for plug in ['tls/qschannelbackend.dll','platforms/qwindows.dll','imageformats/qjpeg.dll','multimedia/windowsmediaplugin.dll']:
 f=d/plug;f.parent.mkdir(exist_ok=True);shutil.copy2(s/'share/qt6/plugins'/plug,f);files.append(f)
seen=set();missing=set()
for f in files:
 for name in re.findall(r'DLL Name: (\S+)',sp.check_output(['objdump','-p',str(f)]).decode(errors='replace')):
  if name.lower().startswith(('api-ms','ext-ms')) or name in seen:continue
  seen.add(name);src=next((x/name for x in (s/'bin',g) if (x/name).exists()),None)
  if src:shutil.copy2(src,d/name);files.append(d/name)
  elif not (P(os.environ['SystemRoot'])/'System32'/name).exists():missing.add(name)
shutil.copy2('LICENSE',d/'LICENSE.txt');shutil.copy2('THIRD_PARTY.md',d/'THIRD_PARTY.md');print('Missing',missing);print('DLL count',len(files));(d/'portable.ini').write_text('portable=1');(d/'qt.conf').write_text('[Paths]\nPlugins=.\n');shutil.copytree(s/'share/licenses',d/'Licenses',dirs_exist_ok=True);raise SystemExit(int(bool(missing)))
