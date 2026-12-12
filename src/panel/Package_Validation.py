from pathlib import Path
import zipfile
root = Path(__file__).resolve().parent
out = root / 'dist' / 'OdysseyWeatherController'
for name in ('OdysseyWeatherController.exe', 'OdysseyWeatherController.asi', '_internal', 'Licenses', 'Build_Dependencies.txt', 'Runtime_Inventory.txt', 'RELEASE_CHECKLIST.txt'):
    if not (out / name).exists():
        raise FileNotFoundError(name)
archive = root / 'Odyssey_Weather_Controller_v1.0_VALIDATION.zip'
assert not (out / '_internal' / 'PySide6' / 'opengl32sw.dll').exists()
with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED) as z:
    for p in sorted(out.rglob('*')):
        if p.is_file():
            z.write(p, p.relative_to(out).as_posix())
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
print('VALIDATION ONLY — NOT CLEARED FOR PUBLIC RELEASE: ' + str(archive))
