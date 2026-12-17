# PyInstaller spec for a self-contained Windows folder build.
from PyInstaller.utils.hooks import collect_all

datas, binaries, hiddenimports = collect_all("PySide6")
a = Analysis(
    ["main.py"], pathex=[],
    binaries=binaries, datas=datas, hiddenimports=hiddenimports,
    hookspath=[], hooksconfig={}, runtime_hooks=[], excludes=[],
    noarchive=False, optimize=1,
)
pyz = PYZ(a.pure)
exe = EXE(pyz, a.scripts, [], exclude_binaries=True, name="AutoportraitWarp",
          debug=False, bootloader_ignore_signals=False, strip=False,
          upx=True, console=False, disable_windowed_traceback=False)
coll = COLLECT(exe, a.binaries, a.datas, strip=False, upx=True,
               upx_exclude=[], name="AutoportraitWarp")
