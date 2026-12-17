@echo off
setlocal
cd /d "%~dp0"
py -3.11 -m venv .venv
call .venv\Scripts\activate.bat
python -m pip install --upgrade pip
pip install -r requirements-dev.txt
python -m unittest discover -s tests -v
pyinstaller --noconfirm --clean --windowed --name AutoportraitWarp --collect-all PySide6 main.py
echo.
echo Build complete: dist\AutoportraitWarp\AutoportraitWarp.exe
pause
