// 河北工程大学新校区校园导航系统
// 数据结构: 图(邻接矩阵 + 邻接表); 最短路径: Dijkstra / Floyd
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <limits>
#include <cctype>

#include "CampusMap.h"
#include "shortestPath.h"

#ifdef _WIN32
#include <windows.h>
#endif

// 去掉行首行尾空白
static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// 读取一行字符串
static std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return trim(line);
}

// 读取一个区间内的整数, 输入非法时重新输入
static int readInt(const std::string& prompt, int low, int high) {
    while (true) {
        std::string line = readLine(prompt);
        std::istringstream iss(line);
        int value;
        if (iss >> value && value >= low && value <= high) return value;
        std::cout << "输入无效，请输入 " << low << " 到 " << high << " 之间的整数。\n";
    }
}

// 等待用户按回车返回主菜单
static void pause() {
    std::cout << "\n按回车返回主菜单...";
    std::string dummy;
    std::getline(std::cin, dummy);
}

// 解析用户输入的场所: 支持编号、名称精确匹配或关键字模糊匹配
static int resolvePlace(const CampusMap& graph) {
    std::string input = readLine("请输入场所编号或名称: ");
    if (input.empty()) return -1;

    bool numeric = !input.empty();
    for (char c : input) if (!isdigit((unsigned char)c)) numeric = false;

    if (numeric) {
        int id = std::stoi(input);
        int idx = graph.findById(id);
        if (idx >= 0) return idx;
        std::cout << "未找到编号为 " << id << " 的场所。\n";
        return -1;
    }

    int exact = graph.findByName(input);
    if (exact >= 0) return exact;

    std::vector<int> hits = graph.searchByKeyword(input);
    if (hits.size() == 1) return hits[0];
    if (hits.size() > 1) {
        std::cout << "命中多个场所，请选择:\n";
        for (size_t i = 0; i < hits.size(); ++i) {
            const Place& p = graph.placeAt(hits[i]);
            std::cout << "  " << i + 1 << ". " << p.name << "\n";
        }
        int choice = readInt("请输入序号: ", 1, (int)hits.size());
        return hits[choice - 1];
    }
    std::cout << "未找到名称包含“" << input << "”的场所。\n";
    return -1;
}

// 输出全部场所列表
static void printPlaceList(const CampusMap& graph) {
    std::cout << "\n===== 校园场所一览(共 " << graph.vertexCount() << " 处) =====\n";
    for (int i = 0; i < graph.vertexCount(); ++i) {
        const Place& p = graph.placeAt(i);
        std::cout << "[" << p.id << "] " << p.name
                  << "  (" << p.category << ")\n";
    }
}

// 场所详情查询
static void showPlaceDetail(const CampusMap& graph) {
    int idx = resolvePlace(graph);
    if (idx < 0) return;
    const Place& p = graph.placeAt(idx);
    std::cout << "\n----- 场所详情 -----\n";
    std::cout << "编号: " << p.id << "\n";
    std::cout << "名称: " << p.name << "\n";
    std::cout << "类别: " << p.category << "\n";
    std::cout << "简介: " << p.desc << "\n";
}

// 查看某场所的邻接道路
static void showNeighbors(const CampusMap& graph) {
    int idx = resolvePlace(graph);
    if (idx < 0) return;
    const Place& p = graph.placeAt(idx);
    std::vector<std::pair<int, int>> adj = graph.neighbors(idx);
    std::cout << "\n" << p.name << " 周边道路(" << adj.size() << " 条):\n";
    for (size_t i = 0; i < adj.size(); ++i) {
        const Place& q = graph.placeAt(adj[i].first);
        std::cout << "  -> " << q.name << "  " << adj[i].second << " 米\n";
    }
}

// 输出一条最短路径的详细结果
static void printPathResult(const CampusMap& graph, const PathResult& result) {
    if (result.distance == INF_WEIGHT) {
        std::cout << "两场所之间目前没有可通行的路线。\n";
        return;
    }
    std::cout << "最短距离: " << result.distance << " 米\n";
    std::cout << "途经 " << result.path.size() << " 个场所:\n  ";
    for (size_t i = 0; i < result.path.size(); ++i) {
        const Place& p = graph.placeAt(result.path[i]);
        if (i > 0) std::cout << " -> ";
        std::cout << p.name;
    }
    std::cout << "\n";
}

// 在终端绘制校园平面示意图, path 为需要高亮的路径顶点下标序列
static void drawMap(const CampusMap& graph, const std::vector<int>& path) {
    const int rows = 22;
    const int cols = 66;
    std::vector<std::string> canvas(rows, std::string(cols, ' '));

    int minX = 100000, maxX = -100000, minY = 100000, maxY = -100000;
    for (int i = 0; i < graph.vertexCount(); ++i) {
        const Place& p = graph.placeAt(i);
        minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
    }

    std::vector<int> row(graph.vertexCount()), col(graph.vertexCount());
    for (int i = 0; i < graph.vertexCount(); ++i) {
        const Place& p = graph.placeAt(i);
        col[i] = (maxX == minX) ? 0 : (int)((p.x - minX) * (cols - 1) / (maxX - minX));
        row[i] = (maxY == minY) ? 0 : (int)((maxY - p.y) * (rows - 1) / (maxY - minY));
        col[i] = std::max(0, std::min(cols - 1, col[i]));
        row[i] = std::max(0, std::min(rows - 1, row[i]));
    }

    std::vector<bool> onPath(graph.vertexCount(), false);
    int start = -1, finish = -1;
    if (!path.empty()) {
        start = path.front();
        finish = path.back();
        for (int idx : path) onPath[idx] = true;
    }

    for (int i = 0; i < graph.vertexCount(); ++i) {
        char mark;
        if (i == start) mark = 'S';
        else if (i == finish) mark = 'E';
        else if (onPath[i]) mark = '*';
        else mark = '#';
        canvas[row[i]][col[i]] = mark;
    }

    std::cout << "\n----- 校园路线示意图(S 起点 / E 终点 / * 途经) -----\n";
    for (int r = 0; r < rows; ++r) std::cout << canvas[r] << "\n";
    std::cout << "图例: S 起点  E 终点  * 途经场所  # 其他场所\n";
}

// 最短路径查询, algorithm 为 "D" 或 "F"
static void queryShortestPath(CampusMap& graph, char algorithm) {
    std::cout << "\n请选择起点:\n";
    int s = resolvePlace(graph);
    if (s < 0) return;
    std::cout << "请选择终点:\n";
    int t = resolvePlace(graph);
    if (t < 0) return;
    if (s == t) {
        std::cout << "起点与终点为同一场所，距离为 0 米。\n";
        return;
    }

    PathResult result;
    if (algorithm == 'D') {
        result = ShortestPath::dijkstra(graph, s, t);
        std::cout << "\n【Dijkstra 最短路径】\n";
    } else {
        result = ShortestPath::floyd(graph, s, t);
        std::cout << "\n【Floyd 最短路径】\n";
    }
    printPathResult(graph, result);
    if (!result.path.empty()) drawMap(graph, result.path);
}

// Floyd 全源最短距离: 查看某场所到其余各场所的最短距离
static void showSourceDistances(CampusMap& graph) {
    int s = resolvePlace(graph);
    if (s < 0) return;
    std::vector<std::vector<int>> table = ShortestPath::floydDistanceTable(graph);
    const Place& from = graph.placeAt(s);
    std::cout << "\n从【" << from.name << "】到各场所的最短距离(Floyd):\n";
    for (int j = 0; j < graph.vertexCount(); ++j) {
        const Place& p = graph.placeAt(j);
        std::cout << "  " << p.name;
        if (j == s) {
            std::cout << "  0 米(自身)\n";
        } else if (table[s][j] == INF_WEIGHT) {
            std::cout << "  不可达\n";
        } else {
            std::cout << "  " << table[s][j] << " 米\n";
        }
    }
}

// 新增或修改道路
static void addOrUpdateEdge(CampusMap& graph) {
    std::cout << "请选择第一个场所:\n";
    int u = resolvePlace(graph);
    if (u < 0) return;
    std::cout << "请选择第二个场所:\n";
    int v = resolvePlace(graph);
    if (v < 0) return;
    if (u == v) {
        std::cout << "不能在同一场所之间添加道路。\n";
        return;
    }
    int w = readInt("请输入道路长度(米, 正整数): ", 1, 100000);

    if (graph.hasEdge(u, v)) {
        if (graph.updateWeight(u, v, w)) {
            std::cout << "道路长度已更新为 " << w << " 米。\n";
        }
    } else {
        if (graph.addEdge(u, v, w)) {
            std::cout << "新道路添加成功，长度 " << w << " 米。\n";
        }
    }
}

// 删除道路
static void deleteEdge(CampusMap& graph) {
    std::cout << "请选择道路一端的场所:\n";
    int u = resolvePlace(graph);
    if (u < 0) return;
    std::cout << "请选择道路另一端的场所:\n";
    int v = resolvePlace(graph);
    if (v < 0) return;
    if (graph.removeEdge(u, v)) {
        std::cout << "道路已删除。\n";
    } else {
        std::cout << "两场所之间不存在直接道路，删除失败。\n";
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    CampusMap graph;
    // 依次尝试可能的数据文件路径
    std::vector<std::string> candidates;
    candidates.push_back("../data/campus.txt");
    candidates.push_back("data/campus.txt");
    candidates.push_back("./campus.txt");

    bool loaded = false;
    for (const std::string& path : candidates) {
        if (graph.loadFromFile(path)) {
            loaded = true;
            std::cout << "已载入校园数据: " << path << "\n\n";
            break;
        }
    }
    if (!loaded) {
        std::cout << "未能找到校园数据文件(campus.txt)，程序退出。\n";
        return 1;
    }

    std::string dataPath = "../data/campus.txt";

    while (true) {
        std::cout << "\n========== 河北工程大学新校区校园导航系统 ==========\n";
        std::cout << "1. 浏览全部场所\n";
        std::cout << "2. 查询场所详情\n";
        std::cout << "3. 查看场所周边道路\n";
        std::cout << "4. Dijkstra 查询最短路径\n";
        std::cout << "5. Floyd 查询最短路径 / 全源距离\n";
        std::cout << "6. 新增或修改道路\n";
        std::cout << "7. 删除道路\n";
        std::cout << "8. 保存数据到文件\n";
        std::cout << "0. 退出系统\n";

        int choice = readInt("请选择功能: ", 0, 8);
        switch (choice) {
            case 1:
                printPlaceList(graph);
                pause();
                break;
            case 2:
                showPlaceDetail(graph);
                pause();
                break;
            case 3:
                showNeighbors(graph);
                pause();
                break;
            case 4:
                queryShortestPath(graph, 'D');
                pause();
                break;
            case 5: {
                std::cout << "1. 两场所间 Floyd 最短路径\n";
                std::cout << "2. 查看某场所到各场所全源距离\n";
                int sub = readInt("请选择: ", 1, 2);
                if (sub == 1) queryShortestPath(graph, 'F');
                else showSourceDistances(graph);
                pause();
                break;
            }
            case 6:
                addOrUpdateEdge(graph);
                pause();
                break;
            case 7:
                deleteEdge(graph);
                pause();
                break;
            case 8:
                if (graph.saveToFile(dataPath)) {
                    std::cout << "数据已保存到 " << dataPath << "。\n";
                } else {
                    std::cout << "保存失败，请检查文件路径。\n";
                }
                pause();
                break;
            case 0:
                std::cout << "感谢使用，再见！\n";
                return 0;
        }
    }
}
