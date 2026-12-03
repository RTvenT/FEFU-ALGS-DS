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


int main() {
    ifstream fin("test.in");
    ofstream fout("test.out");

    int V, E;
    fin >> V >> E;

    Kosaraju solver(V);

    for (int i = 0; i < E; ++i) {
        int u, v;
        fin >> u >> v;
        solver.add_edge(u, v);
    }

    int count = solver.run();

    fout << count << '\n';

    for (int c: solver.get_comp()) {
        fout << c << ' ';
    }
    fout << '\n';

    for (int v: solver.get_order()) {
        fout << v << ' ';
    }
    fout << '\n';

    return 0;
}
