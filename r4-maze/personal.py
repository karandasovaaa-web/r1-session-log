from pathlib import Path
import subprocess,os
os.chdir(Path(__file__).resolve().parent)
if not Path('personal.in').is_file():
    raise SystemExit('Помести personal.in в папку r4-maze рядом с personal.py.')
subprocess.run(['g++','-O2','-std=c++17','-o','solution.exe','src/main.cpp'],check=True)
subprocess.run([str(Path('solution.exe').resolve()),'personal.in','personal.out','--advanced','--draw','personal'],check=True)
lines=Path('personal.out').read_text().splitlines()
if not lines or lines[0].startswith('ERROR'):
    raise SystemExit('Проверь personal.in. '+str(lines))
for line in lines:
    print(*line.split()[:3])
print('Готово: personal.out, personal_DFS.svg, personal_BFS.svg, personal_compare.svg')
