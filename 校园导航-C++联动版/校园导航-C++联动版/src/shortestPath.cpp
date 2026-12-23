#include "shortestPath.h"

#include <algorithm>

PathResult ShortestPath::dijkstra(const CampusMap& graph, int s, int t) {
    int n = graph.vertexCount();
    std::vector<int> dist(n, INF_WEIGHT);   // 起点到各顶点当前最短距离
    std::vector<int> prev(n, -1);            // 最短路径上的前驱顶点
    std::vector<bool> visited(n, false);     // 已确定最短路径的顶点标记

    dist[s] = 0;
    for (int k = 0; k < n; ++k) {
        // 在未访问顶点中选取距离起点最近的顶点 u
        int u = -1;
        int minDist = INF_WEIGHT;
        for (int i = 0; i < n; ++i) {
            if (!visited[i] && dist[i] < minDist) {
                minDist = dist[i];
                u = i;
            }
        }
        if (u == -1) break;
        visited[u] = true;

        // 经由 u 对邻接顶点做松弛操作
        std::vector<std::pair<int, int>> adj = graph.neighbors(u);
        for (size_t e = 0; e < adj.size(); ++e) {
            int v = adj[e].first;
            int w = adj[e].second;
            if (!visited[v] && dist[u] + w < dist[v]) {
                dist[v] = dist[u] + w;
                prev[v] = u;
            }
        }
    }

    PathResult result;
    result.distance = dist[t];
    if (dist[t] == INF_WEIGHT) return result;

    // 由前驱链还原最短路径
    for (int cur = t; cur != -1; cur = prev[cur]) {
        result.path.push_back(cur);
    }
    std::reverse(result.path.begin(), result.path.end());
    return result;
}

std::vector<std::vector<int>> ShortestPath::floydDistanceTable(const CampusMap& graph) {
    int n = graph.vertexCount();
    std::vector<std::vector<int>> dist(n, std::vector<int>(n, INF_WEIGHT));

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            dist[i][j] = graph.getWeight(i, j);
        }
    }

    // 三重循环: 依次以顶点 k 为中间点更新全源最短距离
    for (int k = 0; k < n; ++k) {
        for (int i = 0; i < n; ++i) {
            if (dist[i][k] == INF_WEIGHT) continue;
            for (int j = 0; j < n; ++j) {
                if (dist[k][j] == INF_WEIGHT) continue;
                if (dist[i][k] + dist[k][j] < dist[i][j]) {
                    dist[i][j] = dist[i][k] + dist[k][j];
                }
            }
        }
    }
    return dist;
}

PathResult ShortestPath::floyd(const CampusMap& graph, int s, int t) {
    int n = graph.vertexCount();
    std::vector<std::vector<int>> dist(n, std::vector<int>(n, INF_WEIGHT));
    // nextHop[i][j] 记录 i 到 j 路径上 i 的下一个顶点, 用于路径还原
    std::vector<std::vector<int>> nextHop(n, std::vector<int>(n, -1));

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            dist[i][j] = graph.getWeight(i, j);
            if (i != j && graph.hasEdge(i, j)) nextHop[i][j] = j;
        }
    }

    for (int k = 0; k < n; ++k) {
        for (int i = 0; i < n; ++i) {
            if (dist[i][k] == INF_WEIGHT) continue;
            for (int j = 0; j < n; ++j) {
                if (dist[k][j] == INF_WEIGHT) continue;
                if (dist[i][k] + dist[k][j] < dist[i][j]) {
                    dist[i][j] = dist[i][k] + dist[k][j];
                    nextHop[i][j] = nextHop[i][k];
                }
            }
        }
    }

    PathResult result;
    result.distance = dist[s][t];
    if (dist[s][t] == INF_WEIGHT) return result;

    int cur = s;
    result.path.push_back(cur);
    while (cur != t) {
        cur = nextHop[cur][t];
        result.path.push_back(cur);
    }
    return result;
}
