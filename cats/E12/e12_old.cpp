#include <bits/stdc++.h>


using namespace std;


int main() {
    string mode;
    int k;

    cin >> mode;
    cin >> k;

    int n = k*k;

    vector<vector<int>> field(n, vector<int>(n));
    vector<vector<bool>> used_row(n, vector<bool>(n+1, false));
    vector<vector<bool>> used_col(n, vector<bool>(n+1, false));
    vector<vector<bool>> used_block(n, vector<bool>(n+1, false));
    vector<vector<vector<int>>> id(n, vector<vector<int>>(n, vector<int>(n+1, 0))); // 0 - not var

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

    int v_last = 1;
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            if (field[r][c] == 0) {
                for (int v = 1; v <= n; ++v) {
                    if (!(used_row[r][v] || used_col[c][v] || used_block[r/k * k + c/k][v])) {
                        id[r][c][v] = v_last++;
                    }
                }
            }
        }
    }
    v_last--;

    

    

    return 0;
}
