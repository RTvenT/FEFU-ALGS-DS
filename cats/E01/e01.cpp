#include <bits/stdc++.h>

using namespace std;


class Kosaraju {
private:
    int n;

    vector<vector<int>> graph;    
    vector<vector<int>> graphT;   
    vector<int> order; // from dfs
    vector<int> comp;             
    vector<bool> visited;         
 
    void dfs1(int v) {
        visited[v] = true;

        for (int to: graph[v]) {
            if (!visited[to]) {
                dfs1(to);
            }
        }

        order.push_back(v);
    }

    void dfs2(int v, int c) {
        comp[v] = c;  

        for (int to: graphT[v]) { 
            if (comp[to] == -1) { 
                dfs2(to, c);
            }
        }
    }

public:
    Kosaraju(int n):
        n(n),
        graph(n),
        graphT(n),
        comp(n, -1),
        visited(n, false) {}

    void add_edge(int u, int v) {
        graph[u].push_back(v);
        graphT[v].push_back(u);
    }

    int run() {
        order.clear();
        fill(comp.begin(), comp.end(), -1);
        fill(visited.begin(), visited.end(), false);

        for (int v = 0; v < n; ++v) {
            if (!visited[v]) {
                dfs1(v);
            }
        }

        int count = 0;

        for (int i = n-1; i >= 0; --i) {
            if (comp[order[i]] == -1) {
                dfs2(order[i], count++);
            }
        }

        return count;
    }

    const vector<int>& get_comp() const {
        return comp;
    }

    const vector<int>& get_order() const {
        return order;
    }
};


int lit_to_vertex(int i) {
    if (i < 0) {
        return 2 * (-i - 1) + 1;
    } else {
        return 2 * (i - 1);
    }
}


int main() {
    int m;
    cin >> m;

    string line;
    getline(cin, line);

    vector<pair<int, int>> clauses;
    int N = 0;

    for (int i = 0; i < m; ++i) {
        getline(cin, line);

        istringstream ss(line);
        vector<int> literals;
        
        int x;
        while(ss >> x) literals.push_back(x);

        if (literals.size() == 1) literals.push_back(literals[0]); // a -> a || a

        clauses.push_back({literals[0], literals[1]});
        N = max(N, max(abs(literals[0]), abs(literals[1])));
    }


    Kosaraju solver(2*N);

    for (pair<int, int> lit: clauses) {
        int a = lit_to_vertex(lit.first);
        int b = lit_to_vertex(lit.second);

        solver.add_edge(a^1, b);
        solver.add_edge(b^1, a);
    }

    int comp_cnt = solver.run();
    vector<int> comp = solver.get_comp();

    for (int v = 0; v < 2*N; v += 2) {
        if (comp[v] == comp[v^1]) {
            cout << -1;
            return 0;
        }
    }

    for (int v = 0; v < 2*N; v += 2) {
        if (comp[v] > comp[v^1]) cout << 1;
        else cout << 0;

        cout << ' ';
    }

    return 0;
}