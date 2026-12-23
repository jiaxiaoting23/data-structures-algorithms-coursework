#include "CampusMap.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <set>

// 去掉行首行尾空白
static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// 按空白拆分字符串
static std::vector<std::string> splitTokens(const std::string& line) {
    std::vector<std::string> tokens;
    std::istringstream iss(line);
    std::string token;
    while (iss >> token) tokens.push_back(token);
    return tokens;
}

CampusMap::CampusMap() {
    for (int i = 0; i < MAXV; ++i) {
        adjList[i] = nullptr;
        for (int j = 0; j < MAXV; ++j) {
            adjMatrix[i][j] = (i == j) ? 0 : INF_WEIGHT;
        }
    }
}

CampusMap::~CampusMap() {
    clearGraph();
}

void CampusMap::clearGraph() {
    for (int i = 0; i < MAXV; ++i) {
        EdgeNode* p = adjList[i];
        while (p != nullptr) {
            EdgeNode* q = p->next;
            delete p;
            p = q;
        }
        adjList[i] = nullptr;
    }
}

void CampusMap::rebuildAdjList() {
    clearGraph();
    int n = (int)places.size();
    for (int i = 0; i < n; ++i) {
        EdgeNode* tail = nullptr;
        for (int j = 0; j < n; ++j) {
            if (i != j && adjMatrix[i][j] != INF_WEIGHT) {
                EdgeNode* node = new EdgeNode();
                node->adjvex = j;
                node->weight = adjMatrix[i][j];
                node->next = nullptr;
                if (adjList[i] == nullptr) {
                    adjList[i] = node;
                } else {
                    tail->next = node;
                }
                tail = node;
            }
        }
    }
}

bool CampusMap::loadFromFile(const std::string& path) try {
    std::ifstream fin(path);
    if (!fin.is_open()) return false;

    places.clear();
    for (int i = 0; i < MAXV; ++i) {
        for (int j = 0; j < MAXV; ++j) {
            adjMatrix[i][j] = (i == j) ? 0 : INF_WEIGHT;
        }
    }

    std::string line;
    int n = 0, m = 0;
    enum { READ_N, READ_NODES, READ_M, READ_EDGES } stage = READ_N;
    int nodeRead = 0, edgeRead = 0;

    while (getline(fin, line)) {
        std::string t = trim(line);
        if (t.empty() || t[0] == '#') continue;
        std::vector<std::string> tokens = splitTokens(t);

        if (stage == READ_N) {
            if (tokens.size()==2 && tokens[0] == "N") {
                n = std::stoi(tokens[1]);
                if(n<1 || n>MAXV) return false;
                stage = READ_NODES;
            }
        } else if (stage == READ_NODES) {
            if(tokens.size()<5) return false;
            Place p;
            p.id = std::stoi(tokens[0]);
            if(findById(p.id)>=0) return false;
            p.name = tokens[1];
            p.category = tokens[2];
            p.x = std::stoi(tokens[tokens.size() - 2]);
            p.y = std::stoi(tokens[tokens.size() - 1]);
            p.desc = "";
            for (size_t k = 3; k + 2 < tokens.size(); ++k) {
                p.desc += tokens[k];
            }
            places.push_back(p);
            ++nodeRead;
            if (nodeRead == n) stage = READ_M;
        } else if (stage == READ_M) {
            if (tokens.size()==2 && tokens[0] == "M") {
                m = std::stoi(tokens[1]);
                stage = READ_EDGES;
            }
        } else {
            if(tokens.size()!=3) return false;
            int u = std::stoi(tokens[0]);
            int v = std::stoi(tokens[1]);
            int w = std::stoi(tokens[2]);
            int iu = findById(u);
            int iv = findById(v);
            if (iu<0 || iv<0 || iu==iv || w<1 || w>100000) return false;
            {
                adjMatrix[iu][iv] = w;
                adjMatrix[iv][iu] = w;
            }
            ++edgeRead;
            if (edgeRead == m) break;
        }
    }
    fin.close();

    if (places.empty() || stage!=READ_EDGES || edgeRead!=m) return false;
    rebuildAdjList();
    return true;
}

catch (const std::exception&) { return false; }

bool CampusMap::saveToFile(const std::string& path) const {
    std::ofstream fout(path);
    if (!fout.is_open()) return false;

    fout << "# 河北工程大学新校区校园导航数据文件" << std::endl;
    fout << "# 节点: 编号 名称 类别 简介 x y; 道路: 起点 终点 长度(米)" << std::endl;
    int n = (int)places.size();
    fout << "N " << n << std::endl;
    for (const Place& p : places) {
        fout << p.id << ' ' << p.name << ' ' << p.category << ' '
             << p.desc << ' ' << p.x << ' ' << p.y << std::endl;
    }

    int edgeCount = 0;
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (adjMatrix[i][j] != INF_WEIGHT) ++edgeCount;
        }
    }
    fout << "M " << edgeCount << std::endl;
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (adjMatrix[i][j] != INF_WEIGHT) {
                fout << places[i].id << ' ' << places[j].id << ' '
                     << adjMatrix[i][j] << std::endl;
            }
        }
    }
    return true;
}

int CampusMap::vertexCount() const {
    return (int)places.size();
}

const Place& CampusMap::placeAt(int index) const {
    return places[index];
}

int CampusMap::findById(int id) const {
    for (int i = 0; i < (int)places.size(); ++i) {
        if (places[i].id == id) return i;
    }
    return -1;
}

int CampusMap::findByName(const std::string& name) const {
    for (int i = 0; i < (int)places.size(); ++i) {
        if (places[i].name == name) return i;
    }
    return -1;
}

std::vector<int> CampusMap::searchByKeyword(const std::string& key) const {
    std::vector<int> result;
    for (int i = 0; i < (int)places.size(); ++i) {
        if (places[i].name.find(key) != std::string::npos) {
            result.push_back(i);
        }
    }
    return result;
}

std::vector<std::pair<int, int>> CampusMap::neighbors(int index) const {
    std::vector<std::pair<int, int>> result;
    int n = (int)places.size();
    for (int j = 0; j < n; ++j) {
        if (index != j && adjMatrix[index][j] != INF_WEIGHT) {
            result.push_back(std::make_pair(j, adjMatrix[index][j]));
        }
    }
    return result;
}

bool CampusMap::addEdge(int u, int v, int weight) {
    if (u == v || weight <= 0) return false;
    if (adjMatrix[u][v] != INF_WEIGHT) return false;
    adjMatrix[u][v] = weight;
    adjMatrix[v][u] = weight;
    rebuildAdjList();
    return true;
}

bool CampusMap::removeEdge(int u, int v) {
    if (adjMatrix[u][v] == INF_WEIGHT) return false;
    adjMatrix[u][v] = INF_WEIGHT;
    adjMatrix[v][u] = INF_WEIGHT;
    rebuildAdjList();
    return true;
}

bool CampusMap::updateWeight(int u, int v, int weight) {
    if (weight <= 0) return false;
    if (adjMatrix[u][v] == INF_WEIGHT) return false;
    adjMatrix[u][v] = weight;
    adjMatrix[v][u] = weight;
    rebuildAdjList();
    return true;
}

int CampusMap::getWeight(int u, int v) const {
    return adjMatrix[u][v];
}

bool CampusMap::hasEdge(int u, int v) const {
    return adjMatrix[u][v] != INF_WEIGHT;
}
