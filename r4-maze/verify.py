"""Независимая сверка ответов с рекурсивным DFS, очередью и heapq."""
from pathlib import Path
import itertools, random, subprocess, heapq, collections, tempfile, sys

exe = Path(__file__).resolve().parent / 'solution.exe'
sys.setrecursionlimit(5000)

def check(data, tmp, personal=False):
    header, *grid = data.splitlines()
    order = header.split()[1]
    a = [int(x) for line in grid for x in line.split()]
    w = len(grid[0].split())
    s, e = a.index(10), a.index(9)
    Path(tmp,'i').write_text(data)
    proc=subprocess.run([exe,'i','o','--advanced'],cwd=tmp,text=True,capture_output=True,check=True,timeout=5)
    def edges(v):
     for d in order:
      u=v+dict(U=-w,D=w,L=-1,R=1)[d]
      if 0<=u<len(a) and abs(u%w-v%w)+abs(u//w-v//w)==1 and a[u]!=4:yield d,u
    seen=set()
    def dfs(v,path):
     seen.add(v)
     if v==e:return path
     for d,u in edges(v):
      if u not in seen:
       ans=dfs(u,path+d)
       if ans:return ans
    def fmt(path,n):return f'{len(path)} {n} {path}' if path else f'NO {n}'
    ref='DFS '+fmt(dfs(s,''),len(seen))
    q=collections.deque([(s,'')]);seen={s};n=0;bp=None
    while q:
     v,path=q.popleft();n+=1
     if v==e:bp=path;break
     for d,u in edges(v):
      if u not in seen:seen.add(u);q.append((u,path+d))
    assert Path(tmp,'o').read_text().splitlines()==[ref,'BFS '+fmt(bp,n)]
    def cost(u):return 3 if u%5==0 else 1
    stats=proc.stderr.splitlines()
    assert len(stats)==3
    for name,line in zip(['BFS','DIJKSTRA','ASTAR'],stats):
     fields=line.split();assert fields[0]==name
     c,count,length=map(int,fields[1:4]);path=fields[4] if length else ''
     v=s;total=0
     for d in path:v=dict(edges(v))[d];total+=cost(v)
     assert len(path)==length and (v==e and c==total if bp else c==-1 and not path)
     if name=='BFS':assert count==n and path==(bp or '');continue
     def heuristic(v):return (abs(v%w-e%w)+abs(v//w-e//w)) if name=='ASTAR' else 0
     done=set();q=[(heuristic(s),s,0)]
     while q:
      _,v,g=heapq.heappop(q)
      if v in done:continue
      done.add(v)
      if v==e:assert c==g;break
      for d,u in edges(v):heapq.heappush(q,(g+cost(u)+heuristic(u),u,g+cost(u)))
     assert count==len(done)

    if personal:
        assert order=='RLUD' and len(grid)==41 and w==45
        assert Path(tmp,'o').read_text()==exe.with_name('personal.out').read_text()
        print('personal.out OK, DFS/BFS paths and counts, Dijkstra and A* OK')

random.seed(42)
with tempfile.TemporaryDirectory(dir=exe.parent) as tmp:
    check(exe.with_name('personal.in').read_text(),tmp,True)
    for order in itertools.permutations('UDLR'):
        for k in range(10):
            w,h=random.randint(2,11),random.randint(1,10)
            s,e=random.sample(range(w*h),2)
            a=[random.choice([2,2,2,4]) for i in range(w*h)]
            a[s],a[e]=10,9
            data='ORDER '+''.join(order)+'\n'+'\n'.join(' '.join(map(str,a[i:i+w])) for i in range(0,len(a),w))
            check(data,tmp)
print('240 OK')
