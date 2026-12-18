"""Run pixel comparisons for fresh, repeated and blended sky frames."""
from pathlib import Path
import subprocess
import sys

if __name__ == '__main__':
    tools = Path(__file__).resolve().parents[1] / 'tools/theme_compiler/smooth'
    subprocess.run([sys.executable, str(tools / 'check_scene.py')], check=True)
