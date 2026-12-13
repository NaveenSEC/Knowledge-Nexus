"""Run every lab in order:  python run_all.py"""
import pathlib
import runpy

for f in sorted(pathlib.Path(__file__).parent.glob("[0-9][0-9]_*.py")):
    runpy.run_path(str(f), run_name="__main__")
