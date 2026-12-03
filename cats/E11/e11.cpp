#include <bits/stdc++.h>


using namespace std;


void gen_combinations(vector<int>& cur, const vector<int>& vars, set<vector<int>>& seen, vector<vector<int>>& clauses, int size, int start, int sign) {
    if (cur.size() == size) {
        if (seen.insert(cur).second) {
            clauses.push_back(cur);
        }
    }

    for (int i = start; i < vars.size(); ++i) { 
        cur.push_back(sign * vars[i]);
        gen_combinations(cur, vars, seen, clauses, size, i+1, sign);
        cur.pop_back();
    }
}


int main() {
    int n, m;
    cin >> n >> m;

    vector<vector<int>> field(n, vector<int>(m));
    int di[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
    int dj[8] = {-1, 0, 1, -1, 1, -1, 0, 1};


    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            cin >> field[i][j];
        }
    }

    vector<vector<int>> id(n, vector<int>(m, -1));
    vector<vector<int>> clauses;
    set<vector<int>> seen;

    int cur_id = 1;

    for (int k = 0; k < 9; ++k) {
        // field traversal
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {   
                if (field[i][j] != k) continue;
                
                vector<int> vars;

                // neighbour traversal
                for (int d = 0; d < 8; ++d) {
                    int i_n = i + di[d];
                    int j_n = j + dj[d];

                    // borders
                    if ((0 <= i_n && i_n <= n-1) && (0 <= j_n && j_n <= m-1)) {
                        // closed cell  
                        if(field[i_n][j_n] == -1) {
                            if (id[i_n][j_n] == -1) id[i_n][j_n] = cur_id++;
                            vars.push_back(id[i_n][j_n]);
                        }
                    }
                }

                int s = vars.size();
                vector<int> cur;

                if (k > s) continue;

                // n_mines <= K: K+1
                gen_combinations(cur, vars, seen, clauses, k+1, 0, -1);
                // n_mines >= K:  s-k+1
                cur.clear();
                gen_combinations(cur, vars, seen, clauses, s-k+1, 0, 1);
            }
        }
    }


    cout << "p cnf " << cur_id-1 << " " << clauses.size() << '\n';
    for (const vector<int>& c: clauses) { 
        for (int lit: c) {
            cout << lit << ' '; 
        }
        cout << 0 << '\n';
    }

    return 0;
}