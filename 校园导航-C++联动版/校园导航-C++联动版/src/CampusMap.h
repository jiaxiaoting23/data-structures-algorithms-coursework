#ifndef CAMPUSMAP_H
#define CAMPUSMAP_H

#include <string>
#include <vector>
#include <utility>

// 场所允许的最大数量，邻接矩阵与邻接表均按该上限静态分配
const int MAXV = 64;
// 表示两点之间没有直接道路的无穷大权值
const int INF_WEIGHT = 100000000;

// 校园场所信息结构体
struct Place {
    int id;                     // 场所编号
    std::string name;           // 场所名称
    std::string category;       // 场所类别(出入口/教学科研/生活服务等)
    std::string desc;           // 场所简介
    int x;                      // 平面坐标: 向东方向, 单位米
    int y;                      // 平面坐标: 向北方向, 单位米
};

// 邻接表中的边结点
struct EdgeNode {
    int adjvex;                 // 邻接顶点在顶点表中的下标
    int weight;                 // 道路长度, 单位米
    EdgeNode* next;             // 指向下一条边
};

// 校园图: 同时采用邻接矩阵与邻接表两种存储结构
class CampusMap {
public:
    CampusMap();
    ~CampusMap();

    // 从数据文件读入场所与道路, 成功返回 true
    bool loadFromFile(const std::string& path);
    // 将当前图写回数据文件, 成功返回 true
    bool saveToFile(const std::string& path) const;

    // 顶点数量
    int vertexCount() const;
    // 按下标取场所信息
    const Place& placeAt(int index) const;
    // 按编号查找场所, 返回下标; 未找到返回 -1
    int findById(int id) const;
    // 按名称精确查找, 返回下标; 未找到返回 -1
    int findByName(const std::string& name) const;
    // 按名称关键字模糊查找, 返回所有命中下标的向量
    std::vector<int> searchByKeyword(const std::string& key) const;

    // 取某顶点的全部邻接道路, 元素为(邻接下标, 道路长度)
    std::vector<std::pair<int, int>> neighbors(int index) const;

    // 增加一条无向道路; 道路已存在时返回 false
    bool addEdge(int u, int v, int weight);
    // 删除一条无向道路; 道路不存在返回 false
    bool removeEdge(int u, int v);
    // 修改一条道路的长度
    bool updateWeight(int u, int v, int weight);
    // 查询两顶点间直接道路长度; 无边返回 INF_WEIGHT
    int getWeight(int u, int v) const;
    // 判断两顶点间是否有直接道路
    bool hasEdge(int u, int v) const;

private:
    std::vector<Place> places;              // 顶点表(场所集合)
    int adjMatrix[MAXV][MAXV];              // 邻接矩阵存储结构
    EdgeNode* adjList[MAXV];                // 邻接表存储结构

    void clearGraph();                      // 释放图中占用的空间
    void rebuildAdjList();                  // 依据邻接矩阵重建邻接表
};

#endif // CAMPUSMAP_H
