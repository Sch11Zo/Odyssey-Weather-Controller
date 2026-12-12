from pathlib import Path
from importlib.metadata import distributions
import shutil, sys, hashlib
root = Path(__file__).resolve().parent
out = root / 'dist' / 'OdysseyWeatherController'
assert (out / 'OdysseyWeatherController.exe').is_file()
licenses = out / 'Licenses'
licenses.mkdir(exist_ok=True)
report = ['Build environment: ' + sys.version, 'Installed distributions (not necessarily shipped):']
for dist in distributions():
    name = dist.metadata['Name']; version = dist.version
    report.append(f'{name}=={version}')
    for f in dist.files or []:
        if f.suffix.lower() not in ('.py', '.pyc', '.pyd', '.dll', '.exe') and (f.name.lower().startswith(('license', 'licence', 'copying', 'notice', 'copyright')) or 'licenses' in [p.lower() for p in f.parts]):
            if f.is_absolute() or ".." in f.parts: continue
            src = Path(dist.locate_file(f))
            if src.is_file():
                dest = licenses / name / f
                dest.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(src, dest)
for f in ('README.txt','README_PT.txt','CREDITS.txt','LICENSES.txt','THIRD_PARTY_NOTICES.txt','CHANGELOG.txt','RELEASE_CHECKLIST.txt','SOURCE_ACCESS.txt','OdysseyWeatherController.asi'):
    shutil.copy2(root/f,out/f)
for f in (root/'License_Texts').iterdir():
    shutil.copy2(f,licenses/f.name)
# Python installation license, if available.
python_license = Path(sys.base_prefix) / 'LICENSE.txt'
if python_license.is_file():
    shutil.copy2(python_license, licenses / 'Python-3.11.9-LICENSE.txt')
else:
    print('WARNING: Python installation LICENSE.txt not found; obtain official notices before release.')
(out/'Build_Dependencies.txt').write_text('\n'.join(report),encoding='utf-8')
# Remove optional software renderer tested on author PC; keep other DLLs.
(out / "_internal" / "PySide6" / "opengl32sw.dll").unlink(missing_ok=True)
# Keep only English and Brazilian Portuguese Qt translations.
translations = out / '_internal' / 'PySide6' / 'translations'
for p in translations.glob('*.qm'):
    if not p.stem.endswith(('_en', '_pt_BR')):
        p.unlink()
(out/'Runtime_Inventory.txt').write_text('\n'.join(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(out)}' for p in sorted((out/'_internal').rglob('*')) if p.is_file()),encoding='utf-8')
