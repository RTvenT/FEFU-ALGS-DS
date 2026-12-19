#include <bits/stdc++.h>


using namespace std;


void exactly_one(const vector<int>& group) { 
    int n = group.size();
    if (n == 0) return;

    // at least one
    cout << 'a' << ' ';
    for (int v: group) {
        cout << v << ' ';
    }
    cout << 0 << '\n';

    // at most one
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) { 
            cout << 'a' << ' ' << -group[i] << ' ' << -group[j] << ' ' << 0 << '\n'; 
        }
    }
}


bool query(const vector<int>& assumption) {
    cout << 's' << ' ';
    for (int v: assumption) {
        cout << v << ' ';
    }
    cout << 0 << endl; // flush

    string res;
    cin >> res;

    return (res == "SAT");
}


void print_ans(const vector<vector<int>>& field) {
    cout << "ans" << '\n';

    for (auto& row: field) {
        for (int c: row) {
            cout << c << ' ';
        }
        cout << '\n';
    }
}


int main() {
    ios::sync_with_stdio(false);

    string mode;
    int k;

    cin >> mode;
    cin >> k;

    int n = k*k;

    vector<vector<int>> field(n, vector<int>(n));
    vector<vector<bool>> used_row(n, vector<bool>(n+1, false));
    vector<vector<bool>> used_col(n, vector<bool>(n+1, false));
    vector<vector<bool>> used_block(n, vector<bool>(n+1, false));

    vector<vector<vector<int>>> cell_to_id(n, vector<vector<int>>(n, vector<int>(n+1, 0))); // coords and value -> var cell_to_id (0 - not var)
    vector<vector<int>> id_to_cell; // cell_to_id -> (r, c, v)

    id_to_cell.push_back({-1, -1, -1});

    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            int val;
            cin >> val;
            field[r][c] = val;

            if (val != 0) {
                used_row[r][val] = true;
                used_col[c][val] = true;
                used_block[r/k * k + c/k][val] = true;
            } 
        }
    }

    // vars encoding
    int v_last = 1;
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            if (field[r][c] == 0) {
                for (int v = 1; v <= n; ++v) {
                    if (!(used_row[r][v] || used_col[c][v] || used_block[r/k * k + c/k][v])) {
                        cell_to_id[r][c][v] = v_last;
                        id_to_cell.push_back({r, c, v});
                        v_last++;
                    }
                }
            }
        }
    }

    v_last--;
    if (v_last == 0) { // filled field
        print_ans(field);
        return 0;
    }

    // rows with valuesя
    for (int r = 0; r < n; ++r) {
        for (int v = 1; v <= n; ++v) {
            vector<int> group;
            
            for (int c = 0; c < n; ++c) {
                if (cell_to_id[r][c][v] != 0) group.push_back(cell_to_id[r][c][v]);
            }

            exactly_one(group);
        }
    }

    // cols with values
    for (int c = 0; c < n; ++c) {
        for (int v = 1; v <= n; ++v) {
            vector<int> group;

            for (int r = 0; r < n; ++r) {
                if (cell_to_id[r][c][v] != 0) group.push_back(cell_to_id[r][c][v]);
            }

            exactly_one(group);
        }
    }
    
    // blocks with values
    for (int r = 0; r < n; r += k) {
        for (int c = 0; c < n; c += k) {
            // (r, c) - top left corner of the block
            for (int v = 1; v <= n; ++v) {
                vector<int> group;
                
                for (int dr = 0; dr < k; ++dr) {
                    for (int dc = 0; dc < k; ++dc) {
                        if (cell_to_id[r + dr][c + dc][v] != 0) group.push_back(cell_to_id[r + dr][c + dc][v]);
                    }
                }

                exactly_one(group);
            }
        }
    }

    // cells with values
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            vector<int> group;

            for (int v = 1; v <= n; ++v) {
                if (cell_to_id[r][c][v] != 0) group.push_back(cell_to_id[r][c][v]);
            }

            exactly_one(group);
        }
    }


    if (mode == "MODEL") {
        bool sat = query({});

        if (sat) {
            string model;
            cin >> model;

            for (int i = 0; i < model.size(); ++i) {
                vector<int>& cell = id_to_cell[i+1];
                int r = cell[0];
                int c = cell[1];
                int v = cell[2];

                if (model[i] == '1') {
                    field[r][c] = v;
                }
            }

            print_ans(field);
        } else {
            cout << "где то я пр03бался...";
        }
    }
    
    if (mode == "DECISION") {
        // fool search
        for (int i = 1; i <= v_last; ++i) {
            vector<int>& cell = id_to_cell[i];
            int r = cell[0];
            int c = cell[1];
            int v = cell[2];

            if (field[r][c] != 0) continue;

            if (query({i})) {
                field[r][c] = v;
                exactly_one({i});
            } else {
                exactly_one({-i}); 
            }
        }

        print_ans(field);
    }

    
    return 0;
}