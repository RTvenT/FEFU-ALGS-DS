#include <bits/stdc++.h>


using namespace std;


void comb_4_2(vector<int>& cur, const vector<int>& group, int size, int start, int sign) {
    if (cur.size() == size) {
        cout << "a ";
        for (int l: cur) cout << l << ' ';
        cout << "0\n";
        return;
    }

    for (int i = start; i < group.size(); ++i) { 
        cur.push_back(sign * group[i]);
        comb_4_2(cur, group, size, i+1, sign);
        cur.pop_back();
    }
}


void exactly_one(const vector<int>& group, int n) { 
    // at least one
    cout << "a ";
    for (int v: group) {
        cout << v << ' ';
    }
    cout << "0\n";

    // at most one
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) { 
            cout << "a " << -group[i] << ' ' << -group[j] << " 0\n"; 
        }
    }
}


void exactly_two(const vector<int>& group, int n) {
    if (n == 2) {
        cout << "a ";
        cout << group[0] << ' ';
        cout << " 0\n";
        cout << "a ";
        cout << group[1] << ' ';
        cout << " 0\n";
    } else {
        vector<int> cur;
        // at least 2  
        comb_4_2(cur, group, n-1, 0, 1);
        cur.clear();

        // at most 2
        comb_4_2(cur, group, 3, 0, -1);
    }
}


void edge_clause(const vector<int>& group, bool is_terminal) {
    int n = group.size();
    if (n == 0) return;

    if (is_terminal) {
        exactly_one(group, n);
    } else {
        exactly_two(group, n);
    }
}


void color_clause(int edge_id, const vector<int> color_1, const vector<int> color_2) {
    for (int i = 0; i < color_1.size(); ++i) {
        cout << "a " << -edge_id << ' ' << color_1[i] << ' ' << -color_2[i] << " 0\n";
        cout << "a " << -edge_id << ' ' << -color_1[i] << ' ' << color_2[i] << " 0\n";
    }
}


bool query() {
    cout << "s 0" << endl;

    string res;
    cin >> res;

    return (res == "SAT");
}


void dfs(const vector<vector<vector<int>>>& cell_to_id, vector<vector<bool>>& visited, set<int>& clause, const string& model, int r, int c, int* dr, int* dc) {
    if (visited[r][c]) {
        return;
    }

    visited[r][c] = true;

    const vector<int>& edges = cell_to_id[r][c];
    for (int i = 0; i < 4; ++i) {
        if ((edges[i] != 0) && (model[edges[i] - 1] == '1')) {
            clause.insert(-cell_to_id[r][c][i]);
            dfs(cell_to_id, visited, clause, model, r + dr[i], c + dc[i], dr, dc);
        }
    }

    return;
}


void add_assumptions(const vector<set<int>>& assumptions) {
    for (auto& a: assumptions) {
        cout << "a ";
        for (int v: a) {
            cout << v << ' ';
        }
        cout << "0\n"; 
    }
}


void print_ans(int h, int w, int* dr, int* dc, const int* dir_mask, const string& model, const vector<vector<vector<int>>>& cell_to_id) {
    vector<vector<int>> filled_field(h, vector<int>(w, 0));
    
    for (int r = 0; r < h; ++r) {
        for (int c = 0; c < w; ++c) {
            for (int dir = 0; dir < 4; ++dir) {
                int edge_id = cell_to_id[r][c][dir];

                if (edge_id != 0 && model[edge_id - 1] == '1') {
                    filled_field[r][c] += dir_mask[dir];
                }
            }
        }
    }

    cout << "ans\n";
    for (int r = 0; r < h; ++r) {
        for (int c = 0; c < w; ++c) {
            cout << filled_field[r][c] << ' ';
        }
        cout << '\n';
    }
}


int main() {
    int h, w;
    cin >> h >> w;

    vector<vector<int>> field(h, vector<int>(w));

    int k = 0;
    for (int r = 0; r < h; ++r) {
        for (int c = 0; c < w; ++c) {
            int val;
            cin >> val;
            field[r][c] = val;  

            k = max(k, val);
        }
    }

    int B = 0;
    for (int x = k - 1; x > 0; x >>= 1) {
        ++B;
    }

    // vars encoding
    vector<vector<vector<int>>> cell_to_id(h, vector<vector<int>>(w, vector<int>(4, 0)));
    vector<vector<vector<int>>> color_to_id(h, vector<vector<int>>(w, vector<int>(B)));

    int last_id = 1;
    
    for (int r = 0; r < h; ++r) {
        for (int c = 0; c < w; ++c) {
            // right neighbour
            if (c < w-1) {
                cell_to_id[r][c][2] = last_id;
                cell_to_id[r][c+1][0] = last_id++;
            }
            
            // bottom neighbour
            if (r < h-1) {
                cell_to_id[r][c][3] = last_id;
                cell_to_id[r+1][c][1] = last_id++;
            }

            // color encoding
            for (int i = 0; i < B; ++i) {
                color_to_id[r][c][i] = last_id++;
            }
        }
    }

    // clauses 
    for (int r = 0; r < h; ++r) {
        for (int c = 0; c < w; ++c) {
            int val = field[r][c];

            // edges
            vector<int> group;
            for (int dir = 0; dir < 4; ++dir) {
                if (cell_to_id[r][c][dir] != 0) group.push_back(cell_to_id[r][c][dir]);
            }

            edge_clause(group, val != 0);

            // color
            if (val != 0) {
                val--;
                for (int t = 0; t < B; ++t) {
                    int bit = (val >> t) & 1;
                    cout << "a " << (bit ? color_to_id[r][c][t] : -color_to_id[r][c][t]) << " 0\n";
                }
            }
            
            if (r < h-1) {
                color_clause(cell_to_id[r][c][3], color_to_id[r][c], color_to_id[r+1][c]);
            }

            if (c < w-1) {
                color_clause(cell_to_id[r][c][2], color_to_id[r][c], color_to_id[r][c+1]);
            }
        }
    }  


    int dr[4] = {0, -1, 0, 1};
    int dc[4] = {-1, 0, 1, 0};
    const int dir_mask[4] = {
        4, // 0 — left
        1, // 1 — up
        8, // 2 — right
        2  // 3 — down
    };

    set<int> clause;
    vector<set<int>> assumptions;
    

    for (;;) {
        bool sat = query();
        string model;
        if (sat) {
            cin >> model;
        }

        vector<vector<bool>> visited(h, vector<bool>(w, false));
        
        // terminal -> terminal
        for (int r = 0; r < h; ++r) {
            for (int c = 0; c < w; ++c) {
                int val = field[r][c];

                if (val != 0) {
                    dfs(cell_to_id, visited, clause, model, r, c, dr, dc);
                    clause.clear();
                }
            }
        }

        // cycles
        for (int r = 0; r < h; ++r) {
            for (int c = 0; c < w; ++c) {
                if (visited[r][c]) continue;
                vector<vector<bool>> visited_before = visited;

                dfs(cell_to_id, visited, clause, model, r, c, dr, dc);

                clause.clear();

                for (int cr = 0; cr < h; ++cr) {
                    for (int cc = 0; cc < w; ++cc) {
                        bool inside = !visited_before[cr][cc] && visited[cr][cc];

                        if (!inside) continue;

                        for (int dir = 0; dir < 4; ++dir) {
                            int edge_id = cell_to_id[cr][cc][dir];

                            if (edge_id == 0) continue;

                            int nr = cr + dr[dir];
                            int nc = cc + dc[dir];

                            bool neighbour_inside =!visited_before[nr][nc] && visited[nr][nc];

                            if (!neighbour_inside) {
                                clause.insert(edge_id);
                            }
                        }
                    }
                }

                assumptions.push_back(clause);
                clause.clear();
            }
        }

        if (assumptions.empty()) {
            print_ans(h, w, dr, dc, dir_mask, model, cell_to_id);
            break;
        } else {
            add_assumptions(assumptions);
            assumptions.clear();
            continue;
        }
    }

    return 0;
}