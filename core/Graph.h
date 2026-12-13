// Graph.h - undirected weighted graph, used as the Communications Network.
// Vertices are ground stations and satellites; an edge is a radio/fibre link
// whose weight is its latency in milliseconds.
// Stored as an ADJACENCY LIST: a linked list of vertices, and every vertex owns
// a linked list of its edges. Memory is O(V + E) and no matrix is needed.
//
// Algorithms:
//   BFS  (uses our Queue)            - hop-by-hop reachability, fewest hops
//   DFS  (uses our Stack)            - deep exploration order
//   Dijkstra (uses our MinHeap)      - lowest total latency path
//   Path rebuild (uses our Stack)    - prev[] is walked backwards, the stack reverses it
#pragma once
#include <string>
#include <climits>
#include "Models.h"
#include "QueueStack.h"
#include "MinHeap.h"

class Graph {
    struct Vertex;
    struct Edge {
        Vertex* to;
        int latency;
        Edge* next;
    };
    struct Vertex {
        std::string name;
        VertexKind kind;
        Edge* edges;       // head of this vertex's adjacency list
        Vertex* next;      // next vertex in the vertex list
        int idx;           // 0..V-1, renumbered before each algorithm
    };
    struct HeapItem {
        int dist;
        int idx;
        bool operator<(const HeapItem& o) const { return dist < o.dist; }
    };

    Vertex* head = nullptr;
    Vertex* tail = nullptr;
    int vcount = 0;
    int ecount = 0;        // undirected edges

public:
    Graph() = default;
    ~Graph() { clear(); }
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    int vertexCount() const { return vcount; }
    int edgeCount() const { return ecount; }

    bool hasVertex(const std::string& name) const { return find(name) != nullptr; }

    bool kindOf(const std::string& name, VertexKind& out) const {
        Vertex* v = find(name);
        if (!v) return false;
        out = v->kind;
        return true;
    }

    bool addVertex(const std::string& name, VertexKind kind) {
        if (find(name)) return false;
        Vertex* v = new Vertex{name, kind, nullptr, nullptr, vcount};
        if (!head) head = tail = v;
        else { tail->next = v; tail = v; }
        ++vcount;
        return true;
    }

    // Removes the vertex, its own edge list, and every edge pointing to it.
    bool removeVertex(const std::string& name) {
        Vertex* prev = nullptr;
        Vertex* v = head;
        while (v && v->name != name) { prev = v; v = v->next; }
        if (!v) return false;
        for (Vertex* u = head; u; u = u->next)
            if (u != v) unlinkEdge(u, v);
        Edge* e = v->edges;
        while (e) { Edge* nx = e->next; delete e; --ecount; e = nx; }   // one per undirected edge
        if (prev) prev->next = v->next; else head = v->next;
        if (v == tail) tail = prev;
        delete v;
        --vcount;
        return true;
    }

    // Undirected: one Edge node in each endpoint's list.
    bool addEdge(const std::string& a, const std::string& b, int latency) {
        Vertex* va = find(a);
        Vertex* vb = find(b);
        if (!va || !vb || va == vb || edgeBetween(va, vb)) return false;
        va->edges = new Edge{vb, latency, va->edges};
        vb->edges = new Edge{va, latency, vb->edges};
        ++ecount;
        return true;
    }

    bool removeEdge(const std::string& a, const std::string& b) {
        Vertex* va = find(a);
        Vertex* vb = find(b);
        if (!va || !vb || !edgeBetween(va, vb)) return false;
        unlinkEdge(va, vb);
        unlinkEdge(vb, va);
        --ecount;
        return true;
    }

    bool hasEdge(const std::string& a, const std::string& b) const {
        Vertex* va = find(a);
        Vertex* vb = find(b);
        return va && vb && edgeBetween(va, vb);
    }

    int degree(const std::string& name) const {
        Vertex* v = find(name);
        if (!v) return -1;
        int d = 0;
        for (Edge* e = v->edges; e; e = e->next) ++d;
        return d;
    }

    // fn(neighbourName, latency) for every edge of one vertex
    template <typename Fn>
    void forEachNeighbour(const std::string& name, Fn fn) const {
        Vertex* v = find(name);
        if (!v) return;
        for (Edge* e = v->edges; e; e = e->next) fn(e->to->name, e->latency);
    }

    // fn(name, kind, degree)
    template <typename Fn>
    void forEachVertex(Fn fn) const {
        for (Vertex* v = head; v; v = v->next) {
            int d = 0;
            for (Edge* e = v->edges; e; e = e->next) ++d;
            fn(v->name, v->kind, d);
        }
    }

    // fn(a, b, latency) once per undirected edge
    template <typename Fn>
    void forEachEdge(Fn fn) const {
        renumber();
        for (Vertex* v = head; v; v = v->next)
            for (Edge* e = v->edges; e; e = e->next)
                if (v->idx < e->to->idx) fn(v->name, e->to->name, e->latency);
    }

    // Breadth-first search with our Queue. fn(name, hopLevel) in visiting order.
    // blocked(name) == true means the vertex cannot be entered (e.g. decommissioned).
    template <typename Blocked, typename Fn>
    int bfs(const std::string& start, Blocked blocked, Fn fn) const {
        Vertex* s = find(start);
        if (!s) return 0;
        renumber();
        bool* seen = new bool[vcount]();
        int* level = new int[vcount]();
        Queue<Vertex*> q;
        q.enqueue(s);
        seen[s->idx] = true;
        int visited = 0;
        Vertex* u = nullptr;
        while (q.dequeue(u)) {
            fn(u->name, level[u->idx]);
            ++visited;
            for (Edge* e = u->edges; e; e = e->next) {
                Vertex* v = e->to;
                if (!seen[v->idx] && !blocked(v->name)) {
                    seen[v->idx] = true;
                    level[v->idx] = level[u->idx] + 1;
                    q.enqueue(v);
                }
            }
        }
        delete[] seen;
        delete[] level;
        return visited;
    }

    // Depth-first search with our Stack (iterative). fn(name, order).
    template <typename Blocked, typename Fn>
    int dfs(const std::string& start, Blocked blocked, Fn fn) const {
        Vertex* s = find(start);
        if (!s) return 0;
        renumber();
        bool* seen = new bool[vcount]();
        Stack<Vertex*> st;
        st.push(s);
        int order = 0;
        Vertex* u = nullptr;
        while (st.pop(u)) {
            if (seen[u->idx]) continue;
            seen[u->idx] = true;
            fn(u->name, order++);
            for (Edge* e = u->edges; e; e = e->next)
                if (!seen[e->to->idx] && !blocked(e->to->name)) st.push(e->to);
        }
        delete[] seen;
        return order;
    }

    // Dijkstra with our MinHeap. Returns total latency, or -1 if unreachable.
    // pathFn(name, cumulativeLatency) is called for each vertex from source to target.
    // Blocked vertices are never used (neither as relay nor as target).
    template <typename Blocked, typename PathFn>
    int shortestPath(const std::string& from, const std::string& to,
                     Blocked blocked, PathFn pathFn) const {
        Vertex* src = find(from);
        Vertex* dst = find(to);
        if (!src || !dst) return -1;
        renumber();
        const int n = vcount;
        int* dist = new int[n];
        bool* done = new bool[n];
        Vertex** prev = new Vertex*[n];
        Vertex** byIdx = new Vertex*[n];
        for (Vertex* v = head; v; v = v->next) {
            dist[v->idx] = INT_MAX;
            done[v->idx] = false;
            prev[v->idx] = nullptr;
            byIdx[v->idx] = v;
        }

        MinHeap<HeapItem> heap;
        dist[src->idx] = 0;
        heap.push({0, src->idx});
        HeapItem item{};
        while (heap.pop(item)) {
            if (done[item.idx]) continue;            // stale heap entry
            done[item.idx] = true;
            Vertex* u = byIdx[item.idx];
            if (u == dst) break;                     // shortest distance to target is final
            for (Edge* e = u->edges; e; e = e->next) {
                Vertex* v = e->to;
                if (done[v->idx] || blocked(v->name)) continue;
                int nd = dist[u->idx] + e->latency;
                if (nd < dist[v->idx]) {             // relax
                    dist[v->idx] = nd;
                    prev[v->idx] = u;
                    heap.push({nd, v->idx});
                }
            }
        }

        int total = dist[dst->idx] == INT_MAX ? -1 : dist[dst->idx];
        if (total >= 0) {
            // prev[] gives the path backwards; a stack turns it around.
            Stack<Vertex*> path;
            for (Vertex* v = dst; v; v = prev[v->idx]) path.push(v);
            Vertex* v = nullptr;
            while (path.pop(v)) pathFn(v->name, dist[v->idx]);
        }
        delete[] dist;
        delete[] done;
        delete[] prev;
        delete[] byIdx;
        return total;
    }

    void clear() {
        Vertex* v = head;
        while (v) {
            Edge* e = v->edges;
            while (e) { Edge* nx = e->next; delete e; e = nx; }
            Vertex* nv = v->next;
            delete v;
            v = nv;
        }
        head = tail = nullptr;
        vcount = ecount = 0;
    }

private:
    Vertex* find(const std::string& name) const {
        for (Vertex* v = head; v; v = v->next)
            if (v->name == name) return v;
        return nullptr;
    }

    static bool edgeBetween(Vertex* a, Vertex* b) {
        for (Edge* e = a->edges; e; e = e->next)
            if (e->to == b) return true;
        return false;
    }

    // Remove the edge a -> b from a's list (one direction only).
    void unlinkEdge(Vertex* a, Vertex* b) {
        Edge* prev = nullptr;
        for (Edge* e = a->edges; e; prev = e, e = e->next) {
            if (e->to == b) {
                if (prev) prev->next = e->next; else a->edges = e->next;
                delete e;
                return;
            }
        }
    }

    void renumber() const {
        int i = 0;
        for (Vertex* v = head; v; v = v->next) v->idx = i++;
    }
};
