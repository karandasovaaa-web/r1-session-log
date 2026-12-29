#pragma once
#include <iomanip>
#include <sstream>

// При записи анимации положительное событие означает просмотр вершины.
// Отрицательное событие означает откат DFS или добавление соседа в очередь BFS.
// Номера сдвинуты на один, чтобы сохранить знак для клетки 0.
struct Playback {
    vector<unsigned char> paint;  // 0 — проход, 1 — просмотрено, 2 — стек / очередь
    vector<int> active;
    size_t cursor = 0;
    int seen = 0, current = -1;

    explicit Playback(int n) : paint(n) {}
    void advance(const vector<int>& events, size_t count, bool dfs) {
        while (cursor < count) {
            int e = events[cursor++];
            int id = abs(e)-1;
            if (e>0) {
                ++seen;
                current = id;
                paint[id] = dfs ? 2 : 1;
                if (dfs) active.push_back(id);
            } else if (dfs) {
                paint[id] = 1;
                active.pop_back();
                current = active.empty() ? -1 : active.back();
            } else {
                paint[id] = 2;
            }
        }
    }
};

struct MazeView {
    const vector<vector<int>>& grid;
    int rows, cols, start, goal;
    string order;

    void panel(ostream& o, int offset, bool dfs, const vector<unsigned char>& paint,
               int seen, const vector<char>& path, size_t moves, int current=-1,
               bool searching=false, bool moving=false) const {
        const char* color=dfs ? "#cc500e" : "#0869c9";
        const char* light=dfs ? "#ffe4ca" : "#d2eaff";
        string result=searching ? "Идёт поиск" : path.empty() ? "Нет пути" :
            "Ходов  " + to_string(moves);
        o << "<g transform='translate(" << offset << " 0)'>"
          << "<rect x='12' y='12' width='616' height='792' rx='20' fill='white'/>"
          << "<text x='35' y='53' font-size='27' font-weight='bold' fill='" << color << "'>"
          << (dfs ? "DFS" : "BFS") << "</text><text x='110' y='52' font-size='21'>"
          << (dfs ? "Поиск в глубину" : "Поиск в ширину") << "</text>"
          << "<text x='605' y='51' text-anchor='end' font-size='16' fill='#486077'>"
          << cols << " × " << rows << "   ·   " << order << "</text>"
          << "<text x='36' y='92' font-size='20' font-weight='bold'>" << result
          << "</text><text x='604' y='92' text-anchor='end' font-size='20'>Просмотрено  "
          << seen << "</text>";
        double unit=570.0/max(rows,cols);
        o << "<g transform='translate(" << 320-cols*unit/2 << " " << 404-rows*unit/2
          << ") scale(" << unit << ")'>"
          << "<rect width='" << cols << "' height='" << rows << "' fill='#f3f6f9'/>";
        // Объединяем соседние клетки одного цвета в горизонтальные отрезки.
        auto state=[&](int r,int c){return grid[r][c]==4 ? 3 : int(paint[r*cols+c]);};
        for (int k=1;k<=3;++k) {
            o << "<path fill='" << (k==3 ? "#1c3247" : k==2 ? (dfs?"#ffb56a":"#69bbfa") : light)
              << "' d='";
            for (int r=0;r<rows;++r) for (int c=0;c<cols;) {
                if (state(r,c)!=k) {++c; continue;}
                int x=c++;
                while (c<cols && state(r,c)==k) ++c;
                o << "M" << x << " " << r << "H" << c << "v1H" << x << "Z";
            }
            o << "'/>";
        }
        if (max(rows,cols)<=90) {
            o << "<path fill='none' stroke='#6585a0' stroke-opacity='.24' stroke-width='.03' d='";
            for (int x=0;x<=cols;++x) o << "M" << x << " 0V" << rows;
            for (int y=0;y<=rows;++y) o << "M0 " << y << "H" << cols;
            o << "'/>";
        }
        int v=start;
        if (moves) {
            o << "<path fill='none' stroke='" << color
              << "' stroke-width='.31' stroke-linejoin='round' stroke-linecap='round' d='M"
              << start%cols << ".5 " << start/cols << ".5";
            for (size_t i=0;i<moves;++i) {
                int d=dir_index(path[i]);
                v+=DR[d]*cols+DC[d];
                o << (DR[d]?'v':'h') << DR[d]+DC[d];
            }
            o << "'/>";
        }
        auto mark=[&](int id,const char* fill,double radius) {
            o << "<circle cx='" << id%cols << ".5' cy='" << id/cols << ".5' r='" << radius
              << "' fill='" << fill << "' stroke='white' stroke-width='.075'/>";
        };
        mark(start,"#07845d",.41);
        mark(goal,"#d22e5c",.41);
        if (moving && moves<path.size()) mark(v,color,.32);
        if (searching && current>=0) mark(current,color,.32);
        o << "</g>";
        auto legend=[&](int x,int y,const char* fill,const char* text) {
            o << "<circle cx='" << x << "' cy='" << y << "' r='7' fill='" << fill
              << "'/><text x='" << x+15 << "' y='" << y+6 << "' font-size='17'>" << text << "</text>";
        };
        legend(44,728,"#07845d","Старт");
        legend(155,728,"#d22e5c","Выход");
        legend(266,728,"#1c3247","Стена");
        legend(381,728,light,"Просмотрено");
        legend(44,768,color,searching?"Текущая клетка":"Путь");
        if (searching) legend(266,768,dfs?"#ffb56a":"#69bbfa",dfs?"Стек DFS":"Очередь BFS");
        else o << "<text x='604' y='774' text-anchor='end' font-size='17' fill='#486077'>"
               << (path.empty()?"Выход недостижим":dfs?"Первый найденный путь":"Кратчайший по числу ходов") << "</text>";
        o << "</g>";
    }

    template<class F>
    static bool save(const string& file, int width, F draw) {
        ofstream o(file);
        o << setprecision(12)
          << "<svg xmlns='http://www.w3.org/2000/svg' width='" << width
          << "' height='816' viewBox='0 0 " << width << " 816' font-family='Arial, sans-serif' fill='#162d42'>"
          << "<rect width='100%' height='100%' fill='#e9eff4'/>";
        draw(o);
        o << "</svg>";
        o.close();
        return bool(o);
    }

    // Повышенный уровень, п. 4. Сначала показываем поиск, затем движение по найденным путям.
    bool frames(const string& prefix,const vector<int>& de,const vector<int>& be,
                const vector<char>& dp,const vector<char>& bp) const {
        Playback d(rows*cols), b(rows*cols);
        // Сохраняем общую шкалу событий и ограничиваем объём серии.
        size_t steps=max(de.size(),be.size()), moves=max(dp.size(),bp.size());
        size_t a=min<size_t>(steps,180), m=min<size_t>(moves,90);
        for (size_t i=0;i<=a+m;++i) {
            // Оба поиска завершаются одновременно. Это доля выполненного
            // обхода, а не измерение времени.
            size_t t=min(i,a);
            d.advance(de,t*de.size()/a,true);
            b.advance(be,t*be.size()/a,false);
            // В конце поиска убираем подсветку стека и очереди. Ожидающие в очереди клетки ещё не просмотрены.
            if (i==a) {
                for (auto& c:d.paint) if (c==2) c=1;
                for (auto& c:b.paint) if (c==2) c=0;
            }
            size_t j=i<=a ? 0 : i-a;
            ostringstream file;
            file << prefix << "_" << setw(3) << setfill('0') << i << ".svg";
            if (!save(file.str(),1280,[&](ostream& o){
                panel(o,0,true,d.paint,d.seen,dp,m ? j*dp.size()/m : 0,d.current,i<a,i>=a);
                panel(o,640,false,b.paint,b.seen,bp,m ? j*bp.size()/m : 0,b.current,i<a,i>=a);
            })) return false;
        }
        cerr << "FRAMES " << a+1 << " " << m << "\n";
        return true;
    }
};
