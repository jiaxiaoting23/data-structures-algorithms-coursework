// Windows 本地校园导航服务。与控制台共用 CampusMap 和 ShortestPath。
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <windows.h>
#include <shellapi.h>
#include <conio.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include "CampusMap.h"
#include "shortestPath.h"
using namespace std;

static string readFile(const char* path) {
    ifstream in(path, ios::binary);
    if (!in) throw runtime_error(path);
    return string(istreambuf_iterator<char>(in), {});
}

static string jsonName(const string& text) {
    string out="\"";
    for (unsigned char c : text) {
        if (c < 32) throw runtime_error("name");
        if (c == '"' || c == '\\') out+='\\';
        out+=c;
    }
    return out+"\"";
}

// 每次请求构造自己的图，模拟变化不会写回文件或影响其它窗口。
static string query(int from, int to, char method, bool detour) {
    CampusMap graph;
    if (!graph.loadFromFile("data/campus.txt") || graph.vertexCount()!=22)
        throw runtime_error("data/campus.txt");
    auto index=[&](int id) {
        int i=graph.findById(id);
        if (i<0) throw runtime_error("id");
        return i;
    };
    int u=index(5), v=index(7);
    int original=graph.getWeight(u,v);
    bool canChange=original<900;
    if (canChange && detour) graph.updateWeight(u,v,900);

    // 返回场所原编号，避免把算法内部从 0 开始的下标发给地图。
    ostringstream out;
    out<<"{\"names\":[\"\"";
    for(int i=1;i<=22;i++) out<<","<<jsonName(graph.placeAt(index(i)).name);
    out<<"],\"edges\":[";
    bool first=true;
    for(int i=1;i<=22;i++) {
        for(auto edge:graph.neighbors(index(i))) {
            int j=graph.placeAt(edge.first).id;
            if(i>=j) continue;
            if(!first) out<<",";
            out<<"["<<i<<","<<j<<","<<edge.second<<"]";
            first=false;
        }
    }
    out<<"],\"original\":"<<original<<",\"detour\":"<<(canChange&&detour?"true":"false")
       <<",\"algorithm\":\""<<(method=='D'?"Dijkstra":"Floyd")<<"\"";
    PathResult result{INF_WEIGHT,{}};
    if(from && to) {
        int a=index(from), b=index(to);
        result = method=='D' ? ShortestPath::dijkstra(graph,a,b)
                             : ShortestPath::floyd(graph,a,b);
    }
    out<<",\"distance\":"<<(result.distance==INF_WEIGHT?-1:result.distance)<<",\"path\":[";
    for(size_t k=0;k<result.path.size();k++)
        out<<(k?",":"")<<graph.placeAt(result.path[k]).id;
    out<<"]}";
    return out.str();
}

static bool sendAll(SOCKET client,const string& data) {
    size_t pos=0;
    while(pos<data.size()) {
        int count=send(client,data.data()+pos,int(data.size()-pos),0);
        if(count<=0) return false;
        pos+=count;
    }
    return true;
}
static void respond(SOCKET client, const string& body, string type="application/json",
                    string status="200 OK") {
    string h="HTTP/1.1 "+status+"\r\nContent-Type: "+type+
        "\r\nContent-Length: "+to_string(body.size())+
        "\r\nConnection: close\r\nX-Content-Type-Options: nosniff\r\n"
        "X-Frame-Options: DENY\r\nCross-Origin-Resource-Policy: same-origin\r\n";
    h+=type=="image/png"?"Cache-Control: private, max-age=3600\r\n\r\n":
                          "Cache-Control: no-store\r\n\r\n";
    if(sendAll(client,h)) sendAll(client,body);
}

// 仅允许本机地址和指定的三个只读资源，不将请求路径拼接为文件名。
static void handle(SOCKET client,const string& host,const string& html,const string& png) {
    DWORD timeout=800;
    setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,(char*)&timeout,sizeof timeout);
    timeout=4000;
    setsockopt(client,SOL_SOCKET,SO_SNDTIMEO,(char*)&timeout,sizeof timeout);
    string req;
    char buf[2048];
    while(req.find("\r\n\r\n")==string::npos) {
        int n=recv(client,buf,sizeof buf,0);
        if(n<=0 || req.size()+n>16384) return;
        req.append(buf,n);
    }
    istringstream in(req);
    string method,path,version,line;
    in>>method>>path>>version;
    getline(in,line);
    bool valid=false;
    while(getline(in,line) && line!="\r") {
        if(line.size()>=5 && !_strnicmp(line.c_str(),"Host:",5))
            valid=(line.substr(5)==" "+host+"\r");
    }
    if(!valid || method!="GET") return respond(client,"{}","application/json","403 Forbidden");
    if(path=="/") return respond(client,html,"text/html; charset=utf-8");
    if(path=="/base.png") return respond(client,png,"image/png");
    if(path.rfind("/api/route/",0)!=0)
        return respond(client,"{}","application/json","404 Not Found");
    // /api/route/D/4/7/0 依次为算法、起点、终点、是否临时绕行。
    istringstream args(path.substr(11));
    int a,b,mode;
    char algo,x,y,z;
    if(!(args>>algo>>x>>a>>y>>b>>z>>mode) || !args.eof() ||
       (algo!='D' && algo!='F') || x!='/' || y!='/' || z!='/' ||
       a<0 || a>22 || b<0 || b>22 || mode<0 || mode>1)
        return respond(client,"{}","application/json","400 Bad Request");
    try { respond(client,query(a,b,algo,mode!=0)); }
    catch(const exception&) {
        respond(client,"{\"error\":\"campus.txt\"}","application/json","500 Data Error");
    }
}

int main(int argc,char** argv) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleTitleW(L"校园导航系统 | C++ 本地服务");
    bool demo=argc==1 || string(argv[1])!="--no-browser";
    try {
        wchar_t file[32768];
        DWORD len=GetModuleFileNameW(nullptr,file,32768);
        wstring folder(file,len);
        if(!len || !SetCurrentDirectoryW(folder.substr(0,folder.find_last_of(L"\\/")).c_str()))
            throw runtime_error("目录");
        string html=readFile("web/index.html"),png=readFile("web/base.png");
        query(0,0,'D',false);
        WSADATA data;
        if(WSAStartup(MAKEWORD(2,2),&data)) throw runtime_error("Winsock");
        SOCKET listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
        sockaddr_in addr{};
        addr.sin_family=AF_INET;
        addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        int size=sizeof addr;
        if(bind(listener,(sockaddr*)&addr,size) || listen(listener,16) ||
           getsockname(listener,(sockaddr*)&addr,&size))
            throw runtime_error("本机端口");
        string host="127.0.0.1:"+to_string(ntohs(addr.sin_port));
        string url="http://"+host+"/";
        cout<<"河北工程大学新校区校园导航系统\n\n"<<url<<endl;
        if(demo) {
            cout<<"\n请保留此窗口。若浏览器未打开，请复制上面的网址。\n演示结束后按回车或关闭本窗口即可退出。\n";
            ShellExecuteA(nullptr,"open",url.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
        }
        while(true) {
            if(demo && _kbhit() && _getch()==13) break;
            fd_set fds;
            FD_ZERO(&fds); FD_SET(listener,&fds);
            timeval wait{0,200000};
            int ready=select(0,&fds,nullptr,nullptr,&wait);
            if(ready<0) break;
            if(!ready) continue;
            SOCKET client=accept(listener,nullptr,nullptr);
            if(client!=INVALID_SOCKET) {
                handle(client,host,html,png);
                closesocket(client);
            }
        }
        closesocket(listener);
        WSACleanup();
    } catch(const exception& e) {
        cerr<<"无法启动，请完整解压并检查 data 和 web 文件夹。错误位置："<<e.what()<<endl;
        if(demo) {cerr<<"按回车退出。";cin.get();}
        return 1;
    }
}
