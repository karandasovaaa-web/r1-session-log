from pathlib import Path
import statistics, subprocess, tempfile, os
os.chdir(Path(__file__).resolve().parent)
rows=[]
with tempfile.TemporaryDirectory(dir=Path.cwd()) as tmp:
    out=Path(tmp)/'output'
    for f in sorted(Path('bench').glob('maze*.txt')):
        # Меняем заголовок только во временной копии согласно variant.txt.
        trial=Path(tmp)/'trial.in'
        trial.write_bytes(b'ORDER RLUD\n'+f.read_bytes().split(b'\n',1)[1])
        times=[]
        for i in range(7):
            result=subprocess.run([str(Path('solution.exe').resolve()),trial,out,'--bench']+(['--advanced'] if i==6 else [] ),capture_output=True,text=True,check=True)
            t,*stats=[line.split() for line in result.stderr.splitlines()]
            times.append(list(map(float,t[2:])))
        b,d,a=stats
        dfs,bfs=out.read_text().splitlines()
        rows.append([f.stem,int(t[1]),*map(statistics.median,zip(*times)),*dfs.split()[1:3],*bfs.split()[1:3],d[2],a[2],b[1],d[1]])
table='| Файл | Клеток | DFS, мс | BFS, мс | Шаги DFS | Просм. DFS | Шаги BFS | Просм. BFS | Просм. Дейкстры | Просм. A* | Цена BFS | Мин. цена |\n|'+'---|'*12+'\n'
for row in rows: table+='| '+' | '.join(map(str,row))+' |\n'
Path('results.md').write_text('# Замеры для ORDER RLUD\n\n'+table,encoding='utf8')
# Две линейные шкалы позволяют рассмотреть малые поля без наложения точек.
svg = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1100 415" width="1100" height="415" font-family="Arial" font-size="16" fill="#173049">
<rect width="1100" height="415" fill="white"/>"""
for start, subset, title in [(0,rows,"Все поля"),(555,rows[:9],"Поля до 66 049 клеток")]:
    x0=start+72
    ymax=max(max(row[2:4]) for row in subset)*1.08
    xmax=subset[-1][1]
    def x(n): return x0+428*n/xmax
    def y(t): return 340-262*t/ymax
    svg+=f'<text x="{start+20}" y="34" font-weight="bold" font-size="21">{title}</text>'
    svg+=f'<text x="{start+28}" y="62">мс</text>'
    for i in range(5):
        n=xmax*i/4
        t=ymax*i/4
        svg+=f'<path stroke="#d5dfe8" d="M{x0} {y(t)}h428 M{x(n)} 78V340"/>'
        svg+=f'<text x="{x0-10}" text-anchor="end" y="{y(t)+5}">{t:.2f}</text>'
        svg+=f'<text x="{x(n)}" text-anchor="middle" y="366">{n/1000:.1f}</text>'
    svg+=f'<text x="{x0+214}" text-anchor="middle" y="400">Число клеток, тыс.</text>'
    for j,color,name in [(2,"#c44a0a","DFS"),(3,"#0869c9","BFS")]:
        points=" ".join(f"{x(r[1])},{y(r[j])}" for r in subset)
        svg+=f'<text fill="{color}" x="{start+260+j*70}" font-weight="bold" y="35">{name}</text>'
        svg+=f'<polyline stroke="{color}" stroke-width="3" fill="none" points="{points}"/>'
        for r in subset:
            svg+=f'<circle cx="{x(r[1])}" cy="{y(r[j])}" r="4" fill="{color}"><title>{r[0]} — {r[j]} мс</title></circle>'
Path("timing.svg").write_text(svg+"</svg>", encoding="utf8")
print(table)
