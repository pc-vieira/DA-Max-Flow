// Original code by Gonçalo Leão
// Updated by DA 2024/2025 Team

#ifndef DA_TP_CLASSES_GRAPH
#define DA_TP_CLASSES_GRAPH

#include <vector>
#include <limits>

template <class T>
class Edge;

#define INF std::numeric_limits<double>::max()

/************************* Vertex  **************************/

template <class T>
class Vertex {
public:
    explicit Vertex(T in);
    ~Vertex();

    T                      getInfo()     const;
    std::vector<Edge<T>*>  getAdj()      const;
    std::vector<Edge<T>*>  getIncoming() const;
    bool                   isVisited()   const;
    Edge<T>*               getPath()     const;

    void setVisited(bool visited);
    void setPath(Edge<T>* path);

    Edge<T>* addEdge(Vertex<T>* dest, double w);

protected:
    T info;
    std::vector<Edge<T>*> adj;       ///< outgoing edges  (owned by this vertex)
    std::vector<Edge<T>*> incoming;  ///< incoming edges  (non-owning, for BFS back-tracking)

    bool     visited = false;
    Edge<T>* path    = nullptr;      ///< used by Edmonds-Karp BFS to reconstruct augmenting path
};

/********************** Edge  ****************************/

template <class T>
class Edge {
public:
    Edge(Vertex<T>* orig, Vertex<T>* dest, double w);

    Vertex<T>* getDest()   const;
    Vertex<T>* getOrig()   const;
    double     getWeight() const;  ///< capacity
    double     getFlow()   const;

    void setFlow(double flow);

protected:
    Vertex<T>* dest;
    Vertex<T>* orig;
    double     weight;     ///< edge capacity
    double     flow = 0.0; ///< current flow (initialised to 0)
};

/********************** Graph  ****************************/

template <class T>
class Graph {
public:
    ~Graph();

    Vertex<T>*              findVertex(const T& in) const;
    bool                    addVertex(const T& in);
    bool                    addEdge(const T& sourc, const T& dest, double w);

    int                     getNumVertex() const;
    std::vector<Vertex<T>*> getVertexSet() const;

protected:
    std::vector<Vertex<T>*> vertexSet;
};

/************************* Vertex  **************************/

template <class T>
Vertex<T>::Vertex(T in) : info(in) {}

/**
 * @brief Destructor. Deletes all outgoing edges owned by this vertex.
 *        Incoming edges are non-owning pointers; they are freed by the source vertex.
 * @complexity O(degree(v)).
 */
template <class T>
Vertex<T>::~Vertex() {
    for (auto e : adj)
        delete e;
}

/**
 * @brief Adds a directed edge from this vertex to d with capacity w.
 *        Registers the edge in d's incoming list so BFS can traverse backwards.
 * @complexity O(1) amortised.
 */
template <class T>
Edge<T>* Vertex<T>::addEdge(Vertex<T>* d, double w) {
    auto* e = new Edge<T>(this, d, w);
    adj.push_back(e);
    d->incoming.push_back(e);
    return e;
}

template <class T> T                     Vertex<T>::getInfo()     const { return info; }
template <class T> std::vector<Edge<T>*> Vertex<T>::getAdj()      const { return adj; }
template <class T> std::vector<Edge<T>*> Vertex<T>::getIncoming() const { return incoming; }
template <class T> bool                  Vertex<T>::isVisited()   const { return visited; }
template <class T> Edge<T>*              Vertex<T>::getPath()     const { return path; }
template <class T> void Vertex<T>::setVisited(bool v)                   { visited = v; }
template <class T> void Vertex<T>::setPath(Edge<T>* p)                  { path = p; }

/********************** Edge  ****************************/

template <class T>
Edge<T>::Edge(Vertex<T>* orig, Vertex<T>* dest, double w)
    : dest(dest), orig(orig), weight(w), flow(0.0) {}

template <class T> Vertex<T>* Edge<T>::getDest()   const { return dest; }
template <class T> Vertex<T>* Edge<T>::getOrig()   const { return orig; }
template <class T> double      Edge<T>::getWeight() const { return weight; }
template <class T> double      Edge<T>::getFlow()   const { return flow; }
template <class T> void        Edge<T>::setFlow(double f) { flow = f; }

/********************** Graph  ****************************/

/**
 * @brief Destructor. Deletes all vertices; each vertex deletes its own outgoing edges.
 * @complexity O(V + E).
 */
template <class T>
Graph<T>::~Graph() {
    for (auto v : vertexSet)
        delete v;
}

template <class T>
int Graph<T>::getNumVertex() const { return (int)vertexSet.size(); }

template <class T>
std::vector<Vertex<T>*> Graph<T>::getVertexSet() const { return vertexSet; }

/**
 * @brief Linear scan to find a vertex by its info value.
 * @complexity O(V).
 */
template <class T>
Vertex<T>* Graph<T>::findVertex(const T& in) const {
    for (auto v : vertexSet)
        if (v->getInfo() == in)
            return v;
    return nullptr;
}

/**
 * @brief Adds a new vertex. Returns false if a vertex with the same info already exists.
 * @complexity O(V).
 */
template <class T>
bool Graph<T>::addVertex(const T& in) {
    if (findVertex(in) != nullptr)
        return false;
    vertexSet.push_back(new Vertex<T>(in));
    return true;
}

/**
 * @brief Adds a directed edge sourc→dest with capacity w.
 *        Returns false if either endpoint is not in the graph.
 * @complexity O(V).
 */
template <class T>
bool Graph<T>::addEdge(const T& sourc, const T& dest, double w) {
    auto* v1 = findVertex(sourc);
    auto* v2 = findVertex(dest);
    if (v1 == nullptr || v2 == nullptr)
        return false;
    v1->addEdge(v2, w);
    return true;
}

#endif /* DA_TP_CLASSES_GRAPH */