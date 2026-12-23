#ifndef SHORTESTPATH_H
#define SHORTESTPATH_H

#include <vector>
#include "CampusMap.h"

// 最短路径计算结果
struct PathResult {
    int distance;                       // 最短距离(米), 不可达为 INF_WEIGHT
    std::vector<int> path;              // 途经顶点下标序列, 含起点终点
};

class ShortestPath {
public:
    // Dijkstra 算法: 求从 s 到 t 的最短路径
    static PathResult dijkstra(const CampusMap& graph, int s, int t);

    // Floyd 算法: 先求全源最短路径, 再取 s 到 t 的一条最短路径
    static PathResult floyd(const CampusMap& graph, int s, int t);

    // Floyd 算法求全源最短距离表, result[i][j] 为 i 到 j 的最短距离
    static std::vector<std::vector<int>> floydDistanceTable(const CampusMap& graph);
};

#endif // SHORTESTPATH_H
