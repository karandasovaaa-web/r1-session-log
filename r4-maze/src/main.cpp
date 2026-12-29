#include <chrono>
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <queue>
#include <algorithm>
#include <cctype>
#include <limits>
#include <utility>

using namespace std;

// ============================================================
// Направления: U, D, L, R
// ============================================================
const int DR[4] = {-1, 1, 0, 0};
const int DC[4] = {0, 0, -1, 1};
const char DIR[4] = {'U', 'D', 'L', 'R'};

int dir_index(char c) {
    if (c == 'U') return 0;
    if (c == 'D') return 1;
    if (c == 'L') return 2;
    if (c == 'R') return 3;
    return -1;
}

bool is_space_char(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
}

vector<string> split_tokens(const string& s) {
    vector<string> t;
    size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && is_space_char(static_cast<unsigned char>(s[i]))) ++i;
        if (i == s.size()) break;
        size_t j = i;
        while (j < s.size() && !is_space_char(static_cast<unsigned char>(s[j]))) ++j;
        t.emplace_back(s.substr(i, j - i));
        i = j;
    }
    return t;
}

bool parse_int_strict(const string& s, int& out) {
    if (s.empty()) return false;
    size_t i = 0;
    bool neg = false;
    if (s[0] == '-') {
        neg = true;
        i = 1;
        if (i == s.size()) return false;
    }

    long long val = 0;
    for (; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < '0' || c > '9') return false;
        val = val * 10 + (c - '0');
        if (val > 1000000000LL) return false;
    }

    out = neg ? -static_cast<int>(val) : static_cast<int>(val);
    return true;
}

// ============================================================
// Своя min-куча для Дейкстры/A* (повышенный уровень)
// ============================================================
// Р3: меняем сравнение, снимаем ограничение top-k, добавляем извлечение.
struct Candidate {
    long long key;
    int v;

    // В корне кучи лежит наименьший ключ. При равенстве выбираем меньший номер клетки.
    bool operator>(const Candidate& other) const {
        if (key != other.key) {
            return key > other.key;
        }

        return v > other.v;
    }
};

class MinHeap {
private:
    std::vector<Candidate> heap;
    

    void sift_up(size_t i) {
        while (i > 0) {
            size_t parent = (i - 1) / 2;

            if (heap[parent] > heap[i]) {
                std::swap(heap[parent], heap[i]);
                i = parent;
            }
            else {
                break;
            }
        }
    }

    void sift_down(size_t i) {
        while (true) {
            size_t left = 2 * i + 1;
            size_t right = 2 * i + 2;
            size_t smallest = i;

            if (left < heap.size() &&
                heap[smallest] > heap[left]) {
                smallest = left;
            }

            if (right < heap.size() &&
                heap[smallest] > heap[right]) {
                smallest = right;
            }

            if (smallest == i) {
                break;
            }

            std::swap(heap[i], heap[smallest]);
            i = smallest;
        }
    }

public:

    bool empty() const { return heap.empty(); }
    void push(long long key, int v) {
        heap.push_back({key, v});
        sift_up(heap.size()-1);
    }
    Candidate pop() {
        Candidate item = heap.front();
        heap.front() = heap.back();
        heap.pop_back();
        if (!empty()) sift_down(0);
        return item;
    }
};

// Перенос связного стека Р1. Освобождение узлов тоже итеративное.
template<class T> class Stack {
    struct Node { T value; Node* next; };
    Node* head = nullptr;
public:
    Stack() = default;
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;
    ~Stack() { while (!empty()) pop(); }
    bool empty() const { return !head; }
    T& top() { return head->value; }
    void push(T value) { head = new Node{value,head}; }
    void pop() {
        Node* old = head;
        head = old->next;
        delete old;
    }
};

#include "maze_view.h"

int main(int argc, char* argv[]) {
    if (argc < 3) return 1;

    string input_name = argv[1];
    string output_name = argv[2];

    bool advanced = false, bench = false;
    string prefix, frames;
    for (int i=3; i<argc; ++i) {
        string arg = argv[i];
        if (arg=="--advanced") advanced=true;
        else if (arg=="--bench") bench=true;
        else if (arg=="--draw" && i+1<argc) prefix=argv[++i];
        else if (arg=="--frames" && i+1<argc) frames=argv[++i];
        else return 2;
    }
    const bool animate = !frames.empty();
    vector<int> dfs_events, bfs_events;
    if (input_name==output_name) return 1;
    ifstream in(input_name);
    if (!in) return 1;
    ofstream out(output_name);
    if (!in.is_open() || !out.is_open()) return 1;

    // Читаем все строки файла
    vector<string> lines;
    string line;
    int line_count = 0;

    while (getline(in, line)) {
        ++line_count;
        lines.push_back(line);
    }

    // --------------------------------------------------------
    // Первая непустая строка — ORDER
    // --------------------------------------------------------
    int first_idx = -1;
    for (int i = 0; i < static_cast<int>(lines.size()); ++i) {
        vector<string> t = split_tokens(lines[i]);
        if (!t.empty()) {
            first_idx = i;
            break;
        }
    }

    if (first_idx == -1) {
        out << "ERROR " << (line_count + 1) << " bad_header\n";
        return 0;
    }

    vector<string> header = split_tokens(lines[first_idx]);

    if (header.size() != 2 ||
        header[0] != "ORDER" ||
        header[1].size() != 4) {
        out << "ERROR " << (first_idx + 1) << " bad_header\n";
        return 0;
    }

    bool used_dir[4] = {false, false, false, false};
    vector<int> order;

    for (char c : header[1]) {
        int d = dir_index(c);
        if (d == -1 || used_dir[d]) {
            out << "ERROR " << (first_idx + 1) << " bad_header\n";
            return 0;
        }
        used_dir[d] = true;
        order.push_back(d);
    }

    // --------------------------------------------------------
    // Поле
    // --------------------------------------------------------
    vector<vector<int>> grid;
    int rows = 0;
    int cols = -1;

    int sr = -1, sc = -1;
    int er = -1, ec = -1;

    int start_count = 0;
    int end_count = 0;

    for (int i = first_idx + 1; i < static_cast<int>(lines.size()); ++i) {
        vector<string> tokens = split_tokens(lines[i]);
        if (tokens.empty()) continue;

        vector<int> row;
        row.reserve(tokens.size());

        for (const string& token : tokens) {
            int v = 0;
            if (!parse_int_strict(token, v)) {
                out << "ERROR " << (i + 1) << " bad_row\n";
                return 0;
            }

            if (v != 2 && v != 4 && v != 9 && v != 10) {
                out << "ERROR " << (i + 1) << " bad_row\n";
                return 0;
            }

            row.push_back(v);
        }

        if (cols == -1) {
            cols = static_cast<int>(row.size());
        } else if (static_cast<int>(row.size()) != cols) {
            out << "ERROR " << (i + 1) << " bad_row\n";
            return 0;
        }

        // Проверяем маркеры в этой строке
        for (int c = 0; c < static_cast<int>(row.size()); ++c) {
            int v = row[c];

            if (v == 10) {
                ++start_count;
                if (start_count == 1) {
                    sr = rows;
                    sc = c;
                } else if (start_count == 2) {
                    out << "ERROR " << (i + 1) << " bad_markers\n";
                    return 0;
                }
            }

            if (v == 9) {
                ++end_count;
                if (end_count == 1) {
                    er = rows;
                    ec = c;
                } else if (end_count == 2) {
                    out << "ERROR " << (i + 1) << " bad_markers\n";
                    return 0;
                }
            }
        }

        grid.push_back(row);
        ++rows;
    }

    if (start_count == 0 || end_count == 0) {
        out << "ERROR " << (line_count + 1) << " bad_markers\n";
        return 0;
    }

    if (rows == 0 || cols <= 0) {
        out << "ERROR " << (line_count + 1) << " bad_markers\n";
        return 0;
    }

    if (rows > numeric_limits<int>::max()/cols) return 1;
    vector<string>().swap(lines);
    using Clock = chrono::steady_clock;
    const int N = rows * cols;
    // У каждой клетки свой номер. Четырёх соседей вычисляем на месте, список рёбер не нужен.
    auto cell_id = [cols](int r, int c) {
        return r * cols + c;
    };

    // --------------------------------------------------------
    // DFS на явном стеке (повышенный уровень: явный стек)
    // Точно повторяет рекурсивный DFS в порядке ORDER.
    // --------------------------------------------------------
    // Повышенный уровень, п. 1. Кадр в явном стеке хранит состояние одного вызова DFS.
    struct Frame {
        int r;
        int c;
        int next_dir;
        bool entered;
        char move_from_parent;
    };

    auto t0 = Clock::now();
    vector<unsigned char> dfs_visited(N, 0);
    Stack<Frame> st;

    st.push({sr, sc, 0, false, 0});

    int dfs_seen = 0;
    bool dfs_found = false;
    vector<char> dfs_path;

    while (!st.empty()) {
        Frame& f = st.top();

        // После возврата из соседней клетки не считаем эту вершину второй раз.
        if (!f.entered) {
            f.entered = true;

            int id = cell_id(f.r, f.c);
            if (dfs_visited[id]) {
                st.pop();
                continue;
            }

            dfs_visited[id] = 1;
            ++dfs_seen;
            if (animate) dfs_events.push_back(id+1);

            if (f.r == er && f.c == ec) {
                dfs_found = true;
                break;
            }
        }

        if (f.next_dir >= 4) {
            if (animate) dfs_events.push_back(-cell_id(f.r,f.c)-1);
            st.pop();
            continue;
        }

        // До спуска запоминаем следующее направление. После возврата продолжим с него.
        int d = order[f.next_dir++];
        int nr = f.r + DR[d];
        int nc = f.c + DC[d];

        if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;
        if (grid[nr][nc] == 4) continue;

        int nid = cell_id(nr, nc);
        if (dfs_visited[nid]) continue;

        st.push({nr, nc, 0, false, DIR[d]});
    }

    // При успехе в стеке остался путь от старта до выхода. Снимаем ходы в обратном порядке.
    while (!st.empty()) {
        if (st.top().move_from_parent) dfs_path.push_back(st.top().move_from_parent);
        st.pop();
    }
    reverse(dfs_path.begin(),dfs_path.end());
    auto t1 = Clock::now();

    // BFS
    vector<unsigned char> bfs_visited(N, 0);
    vector<int> bfs_parent(N, -1);
    vector<char> bfs_parent_dir(N, 0);

    // Очередь обходит клетки по слоям. ORDER выбирает один из путей минимальной длины.
    queue<int> q;

    int start_id = cell_id(sr, sc);
    int end_id = cell_id(er, ec);

    bfs_visited[start_id] = 1;
    q.push(start_id);

    // Отметка при постановке и просмотр при извлечении различаются.
    vector<unsigned char> extracted;
    if (!prefix.empty()) extracted.resize(N);
    int bfs_seen = 0;
    bool bfs_found = false;
    vector<char> bfs_path;

    while (!q.empty()) {
        int v = q.front();
        q.pop();

        ++bfs_seen;
        if (animate) bfs_events.push_back(v+1);
        if (!extracted.empty()) extracted[v]=1;

        int r = v / cols;
        int c = v % cols;

        if (r == er && c == ec) {
            bfs_found = true;
            break;
        }

        for (int d : order) {
            int nr = r + DR[d];
            int nc = c + DC[d];

            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;
            if (grid[nr][nc] == 4) continue;

            int nid = cell_id(nr, nc);
            if (bfs_visited[nid]) continue;

            // Отмечаем сразу, чтобы клетка попала в очередь лишь раз и сохранила первого родителя.
            bfs_visited[nid] = 1;
            bfs_parent[nid] = v;
            bfs_parent_dir[nid] = DIR[d];
            q.push(nid);
            if (animate) bfs_events.push_back(-nid-1);
        }
    }

    if (bfs_found) {
        // Идём от выхода по родителям, затем разворачиваем ходы в порядке от старта.
        int cur = end_id;
        while (cur != start_id) {
            bfs_path.push_back(bfs_parent_dir[cur]);
            cur = bfs_parent[cur];
            if (cur == -1) break;
        }
        reverse(bfs_path.begin(), bfs_path.end());
    }

    // --------------------------------------------------------
    // Вывод
    // --------------------------------------------------------
    auto t2 = Clock::now();
    if (dfs_found) {
        out << "DFS " << dfs_path.size() << " " << dfs_seen << " ";
        for (char c : dfs_path) out << c;
        out << "\n";
    } else {
        out << "DFS NO " << dfs_seen << "\n";
    }

    if (bfs_found) {
        out << "BFS " << bfs_path.size() << " " << bfs_seen << " ";
        for (char c : bfs_path) out << c;
        out << "\n";
    } else {
        out << "BFS NO " << bfs_seen << "\n";
    }

    // --------------------------------------------------------
    out.close();
    if (!out) return 1;
    // Таймеры охватывают каждый обход и восстановление пути. Чтение и вывод в замер не входят.
    if (bench) {
        using Ms = chrono::duration<double,milli>;
        cerr << "TIME " << N << " " << Ms(t1-t0).count() << " " << Ms(t2-t1).count() << "\n";
    }
    MazeView view{grid,rows,cols,start_id,end_id,header[1]};
    if (!prefix.empty()) {
        auto dfsPanel = [&](ostream& o) {
            view.panel(o,0,true,dfs_visited,dfs_seen,dfs_path,dfs_path.size());
        };
        auto bfsPanel = [&](ostream& o,int offset) {
            view.panel(o,offset,false,extracted,bfs_seen,bfs_path,bfs_path.size());
        };
        if (!view.save(prefix+"_DFS.svg",640,dfsPanel) ||
            !view.save(prefix+"_BFS.svg",640,[&](ostream& o){bfsPanel(o,0);}) ||
            !view.save(prefix+"_compare.svg",1280,[&](ostream& o){
                dfsPanel(o);
                bfsPanel(o,640);
            })) return 3;
    }
    // Повышенный уровень, п. 4. Флаг --frames передаёт события обоих обходов в MazeView::frames.
    if (animate && !view.frames(frames,dfs_events,bfs_events,dfs_path,bfs_path)) return 3;
    // Флаг --advanced включает Дейкстру и A*. Результаты идут в stderr.
    if (advanced) {
        int dseen=0, aseen=0;
        const long long INF = numeric_limits<long long>::max() / 4;

        // Стоимость прохода: детерминированная модель.
        // Обычный проход стоит 1, каждая 5-я клетка — 3.
        auto cell_cost = [&](int r, int c) -> long long {
            if (grid[r][c] == 4) return INF;
            return (cell_id(r, c) % 5 == 0) ? 3 : 1;
        };

        // ---------- Дейкстра ----------
        // Повышенный уровень, п. 2. Дейкстра выбирает клетку с наименьшей ценой пути от старта.
        vector<long long> dist(N, INF);
        vector<int> par(N, -1);
        vector<char> pdir(N, 0);

        MinHeap heap;
        dist[start_id] = 0;
        heap.push(0, start_id);

        while (!heap.empty()) {
            auto item = heap.pop();
            long long d = item.key;
            int v = item.v;

            // После улучшения пути старая запись остаётся в куче. Пропускаем её до подсчёта.
            if (d != dist[v]) continue;
            ++dseen;
            if (v == end_id) break;

            int r = v / cols;
            int c = v % cols;

            for (int dir : order) {
                int nr = r + DR[dir];
                int nc = c + DC[dir];

                if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;
                if (grid[nr][nc] == 4) continue;

                int nid = cell_id(nr, nc);
                long long nd = d + cell_cost(nr, nc);

                // Релаксация. Если через v дешевле, меняем цену и родителя соседней клетки.
                if (nd < dist[nid]) {
                    dist[nid] = nd;
                    par[nid] = v;
                    pdir[nid] = DIR[dir];
                    heap.push(nd, nid);
                }
            }
        }

        vector<char> dpath;
        if (dist[end_id] < INF) {
            int cur = end_id;
            while (cur != start_id) {
                dpath.push_back(pdir[cur]);
                cur = par[cur];
                if (cur == -1) break;
            }
            reverse(dpath.begin(), dpath.end());
        }

        // ---------- A* ----------
        // Повышенный уровень, п. 3. A* использует манхэттенское расстояние. Оно даёт нижнюю оценку цены,
        // потому что за ход можно приблизиться к цели лишь на одну клетку и каждый ход стоит хотя бы 1.
        auto heuristic = [&](int r, int c) -> long long {
            return static_cast<long long>(abs(r - er) + abs(c - ec));
        };

        vector<long long> g(N, INF);
        vector<int> apar(N, -1);
        vector<char> apdir(N, 0);

        MinHeap aheap;
        g[start_id] = 0;
        aheap.push(heuristic(sr, sc), start_id);

        while (!aheap.empty()) {
            auto item = aheap.pop();
            long long fval = item.key;
            int v = item.v;

            int r = v / cols;
            int c = v % cols;

            if (fval != g[v] + heuristic(r, c)) continue;
            ++aseen;
            if (v == end_id) break;

            for (int dir : order) {
                int nr = r + DR[dir];
                int nc = c + DC[dir];

                if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;
                if (grid[nr][nc] == 4) continue;

                int nid = cell_id(nr, nc);
                long long ng = g[v] + cell_cost(nr, nc);

                if (ng < g[nid]) {
                    g[nid] = ng;
                    apar[nid] = v;
                    apdir[nid] = DIR[dir];
                    // Приоритет в куче равен g + h. Здесь g — цена пройденного пути, h — оценка остатка.
                    aheap.push(ng + heuristic(nr, nc), nid);
                }
            }
        }

        vector<char> apath;
        if (g[end_id] < INF) {
            int cur = end_id;
            while (cur != start_id) {
                apath.push_back(apdir[cur]);
                cur = apar[cur];
                if (cur == -1) break;
            }
            reverse(apath.begin(), apath.end());
        }

        // Считаем цену пути BFS по тем же правилам, что у Дейкстры и A*. Старт бесплатный.
        long long bfsCost = bfs_found ? 0 : -1;
        for (int v=end_id; bfs_found && v!=start_id; v=bfs_parent[v])
            bfsCost += cell_cost(v/cols,v%cols);
        if (dist[end_id]!=g[end_id] || bfs_found!=(dist[end_id]<INF)
            || (bfs_found && dist[end_id]>bfsCost)) return 4;
        auto stats = [&](string name,long long cost,int seen,const vector<char>& path) {
            cerr << name << " " << (cost==INF ? -1 : cost) << " " << seen << " "
                 << path.size() << " " << string(path.begin(),path.end()) << "\n";
        };
        stats("BFS",bfsCost,bfs_seen,bfs_path);
        stats("DIJKSTRA",dist[end_id],dseen,dpath);
        stats("ASTAR",g[end_id],aseen,apath);
    }
    return 0;
}
