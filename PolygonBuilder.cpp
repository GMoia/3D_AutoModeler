#include "PolygonBuilder.h"

#include <cmath>
#include <deque>
#include <limits>
#include <QDebug>

//  Polygon2D – metodi Eigen
Eigen::MatrixXd Polygon2D::toEigenV() const
{
    const int n = static_cast<int>(vertices.size());
    Eigen::MatrixXd V(n, 2);
    for (int i = 0; i < n; i++) {
        V(i, 0) = vertices[i].x();
        V(i, 1) = vertices[i].y();
    }
    return V;
}

Eigen::MatrixXi Polygon2D::toEigenE() const
{
    const int n = static_cast<int>(vertices.size());
    Eigen::MatrixXi E(n, 2);
    for (int i = 0; i < n; i++) {
        E(i, 0) = i;
        E(i, 1) = (i + 1) % n;
    }
    return E;
}


//  PolygonBuilder
namespace PolygonBuilder {

namespace {

constexpr double kPi       = 3.14159265358979323846;
constexpr double kTwoPi    = 2.0 * kPi;
constexpr int    kNullVertex = -1; ///< vertice nullo

//  Strutture dati interne

/// Half-edge diretta. Ogni segmento fisico genera due entry consecutive (indici 2k, 2k+1)
/// la "twin" (verso opposto dello stesso segmento), si ottiene con un XOR.
struct HalfEdge {
    int  from;
    int  to;
    bool explored = false;
};

inline int twin(int halfEdgeIdx) { return halfEdgeIdx ^ 1; }

/// Entry della coda: (current, pred) al momento dello split.
struct QueueEntry {
    int vertex;
    int pred;
};

/// Entry dello stack: (current, pred, path.length())
struct StackEntry {
    int    vertex;
    int    pred;
    size_t pathLength;
};

/**
 * @brief Sposta "current" sul nuovo vertice e marca
 *        vertexExplored[newVertex]=true.
 *
 * @param current        [out] Vertice corrente, aggiornato al nuovo valore
 * @param newVertex      Nuovo vertice su cui posizionarsi
 * @param vertexExplored [out] Vettore di esplorazione, aggiornato per newVertex
 */
inline void setCurrent(int& current, int newVertex, std::vector<bool>& vertexExplored)
{
    current = newVertex;
    vertexExplored[newVertex] = true;
}


//  Utilità geometriche

int getOrAddVertex(const QPointF& p, std::vector<QPointF>& verts, double eps)
{
    const double eps2 = eps * eps;
    for (int i = 0; i < static_cast<int>(verts.size()); i++) {
        const double dx = verts[i].x() - p.x();
        const double dy = verts[i].y() - p.y();
        if (dx * dx + dy * dy < eps2) return i; // p è considerato già nel vettore di vertici, all'indice i
    }
    verts.push_back(p);
    return static_cast<int>(verts.size()) - 1; // p è ultimo elemento del vettore, dopo la sua aggiunta
}

double signedArea(const std::vector<QPointF>& verts)
{
    double area = 0.0;
    const int n = static_cast<int>(verts.size());
    for (int i = 0; i < n; i++) {
        const QPointF& a = verts[i];
        const QPointF& b = verts[(i + 1) % n];
        area += (a.x() * b.y()) - (b.x() * a.y());
    }
    return area * 0.5;
}

/**
 * @brief Angolo (in [0, 2π)) della direzione from->to, 0°=Est, CCW crescente.
 *
 * @param from Punto di partenza della direzione
 * @param to   Punto di arrivo della direzione
 * @return     Angolo in radianti, sempre positivo
 */
double angleOf(const QPointF& from, const QPointF& to)
{
    double a = std::atan2(to.y() - from.y(), to.x() - from.x());
    if (a < 0.0) a += kTwoPi; // stesso angolo ma espresso con numero positivo (es: -90° => 270°)
    return a;
}

/**
 * @brief Calcola il numero di scelte di percorso disponibili: edge
 *        incidenti meno (edge esplorati + edge precedente).
 *
 * @param vertexIndex Vertice di cui contare le scelte disponibili
 * @param predVertex  Vertice predecessore, escluso dal conteggio
 * @param halfEdges   Vettore globale delle half-edge
 * @param adj         Tabella di adiacenza
 * @return            Numero di edge percorribili da vertexIndex
 */
int choices(int vertexIndex, int predVertex,
            const std::vector<HalfEdge>& halfEdges,
            const std::vector<std::vector<int>>& adj)
{
    int count = 0;
    for (int h : adj[vertexIndex]) {
        if (halfEdges[h].explored) continue;
        if (halfEdges[h].to == predVertex) continue;
        count++;
    }
    return count;
}

/**
 * @brief default_selection(): Imposta il nuovo next andando verso destra.
 *        La regola geometrica usata per individuare "next" è l'angolo assoluto
 *        minimo (più vicino a Est), dato che pred è null e non c'è una
 *        direzione di arrivo da cui calcolare una svolta relativa.
 *
 * @param current        [in,out] Vertice corrente
 * @param pred           [in,out] Vertice predecessore
 * @param halfEdges      [in,out] Vettore globale delle half-edge
 * @param adj            Tabella di adiacenza
 * @param vertices       Vettore globale dei vertici
 * @param vertexExplored [in,out] Vettore di esplorazione dei vertici
 * @return               Indice della half-edge scelta
 */
int defaultSelection(int& current, int& pred,
                      std::vector<HalfEdge>& halfEdges,
                      const std::vector<std::vector<int>>& adj,
                      const std::vector<QPointF>& vertices,
                      std::vector<bool>& vertexExplored)
{
    int best = -1; // indice edge da percorrere (inzialmente -1)
    double bestAngle = std::numeric_limits<double>::max();
    for (int h : adj[current]) {
        if (halfEdges[h].explored) continue;
        const double ang = angleOf(vertices[current], vertices[halfEdges[h].to]);
        if (ang < bestAngle) { bestAngle = ang; best = h; }
    }

    halfEdges[best].explored = true; // Setta il nuovo edge scelto come esplorato
    const int visitedEdge = best;

    pred    = current;
    setCurrent(current, halfEdges[best].to, vertexExplored);

    return visitedEdge;
}

/**
 * @brief left_most_selection(): svolta più a sinistra (CW minimo)
 *        rispetto alla direzione di arrivo current->pred.
 *        Stessa struttura di defaultSelection.
 *
 * @param current        [in,out] Vertice corrente
 * @param pred           [in,out] Vertice predecessore
 * @param halfEdges      [in,out] Vettore globale delle half-edge
 * @param adj            Tabella di adiacenza
 * @param vertices       Vettore globale dei vertici
 * @param vertexExplored [in,out] Vettore di esplorazione dei vertici
 * @return               Indice della half-edge scelta
 */
int leftMostSelection(int& current, int& pred,
                       std::vector<HalfEdge>& halfEdges,
                       const std::vector<std::vector<int>>& adj,
                       const std::vector<QPointF>& vertices,
                       std::vector<bool>& vertexExplored)
{
    if (pred == kNullVertex)
        return defaultSelection(current, pred, halfEdges, adj, vertices, vertexExplored);

    const double refAngle = angleOf(vertices[current], vertices[pred]); // angolo di inclinazione edge corrente

    int best = -1;
    double bestCw = std::numeric_limits<double>::max();
    for (int h : adj[current]) {
        if (halfEdges[h].explored) continue;
        if (halfEdges[h].to == pred) continue;

        const double targetAngle = angleOf(vertices[current], vertices[halfEdges[h].to]);
        double cw = refAngle - targetAngle; // sottraiamo ad angolo di inclinazione del edge successivo potenziale
        if (cw < 0.0)          cw += kTwoPi;
        else if (cw >= kTwoPi) cw -= kTwoPi;

        if (cw < bestCw) { bestCw = cw; best = h; } // angolo antiorario più grande
    }

    halfEdges[best].explored = true;
    const int visitedEdge = best;

    pred    = current;
    setCurrent(current, halfEdges[best].to, vertexExplored);

    return visitedEdge;
}

/**
 * @brief Verifica che un vertice sia nella coda.
 *
 * @param vertex Vertice da cercare
 * @param queue  Coda in cui cercare
 * @return       true se vertex è presente in queue
 */
bool isInQueue(int vertex, const std::deque<QueueEntry>& queue)
{
    for (const auto& e : queue)
        if (e.vertex == vertex) return true;
    return false;
}

/**
 * @brief make_polygon(path): costruisce un Polygon2D dalla sequenza di half-edge.
 *        Scarta i risultati degeneri o con area con segno <= 0.
 *
 * @param edgeSeq   Sequenza di indici di half-edge che formano il ciclo
 * @param vertices  Vettore globale dei vertici
 * @param halfEdges Vettore globale delle half-edge
 * @param result    [out] Lista dei poligoni, a cui viene aggiunto il nuovo
 *                  poligono se valido
 */
void makePolygon(const std::vector<int>& edgeSeq,
                  const std::vector<QPointF>& vertices,
                  const std::vector<HalfEdge>& halfEdges,
                  std::vector<Polygon2D>& result)
{
    if (edgeSeq.size() < 3) return;

    Polygon2D poly;
    poly.vertices.reserve(edgeSeq.size());
    poly.vertices.push_back(vertices[halfEdges[edgeSeq.front()].from]);
    for (int h : edgeSeq)
        poly.vertices.push_back(vertices[halfEdges[h].to]);

    poly.vertices.pop_back(); // rimuove il duplicato di chiusura

    if (signedArea(poly.vertices) <= 0.0) return;

    result.push_back(std::move(poly));
}

/**
 * @brief Algoritmo di esplorazione per una singola componente connessa.
 *
 * @param startVertex    Vertice di partenza della componente
 * @param vertices       Vettore globale dei vertici
 * @param halfEdges      [in,out] Vettore globale delle half-edge
 * @param adj            Tabella di adiacenza
 * @param vertexExplored [in,out] Vettore di esplorazione dei vertici
 * @param result         [out] Lista dei poligoni, aggiornata con quelli
 *                       trovati in questa componente
 */
void runFindPolygons(int startVertex,
                      const std::vector<QPointF>& vertices,
                      std::vector<HalfEdge>& halfEdges,
                      const std::vector<std::vector<int>>& adj,
                      std::vector<bool>& vertexExplored,
                      std::vector<Polygon2D>& result)
{
    // ---- init() ----
    int current = startVertex;
    vertexExplored[current] = true;
    int start   = startVertex;
    int pred    = kNullVertex;
    bool addToPath     = false;
    bool isQueueActive = false;

    std::vector<int>        path;   // sequenza di half-edge percorse
    std::deque<QueueEntry>  queue;
    std::vector<StackEntry> stack;  // usato come stack

    // ---- mainloop() ----
    while (!isQueueActive || !queue.empty() || choices(current, pred, halfEdges, adj) != 0) {

        if (choices(current, pred, halfEdges, adj) > 1) {

            if (!addToPath)     addToPath = true;
            if (!isQueueActive) isQueueActive = true;

            queue.push_back({current, pred});
            stack.push_back({current, pred, path.size()});

            int visitedEdge;
            if (pred == kNullVertex)
                visitedEdge = defaultSelection(current, pred, halfEdges, adj, vertices, vertexExplored);
            else
                visitedEdge = leftMostSelection(current, pred, halfEdges, adj, vertices, vertexExplored);

            if (addToPath) path.push_back(visitedEdge);
        }
        else {

            if (choices(current, pred, halfEdges, adj) == 0) {

                if (!isQueueActive) {
                    break;
                }
                else {

                    if (isInQueue(current, queue)) {

                        if (current == queue.front().vertex) {
                            stack.clear();
                            queue.pop_front();

                            if (!queue.empty()) {
                                start = queue.front().vertex;
                                current = start;
                                pred = queue.front().pred;

                                path.clear();

                                stack.push_back({current, pred, path.size()});
                            }
                        }
                        else if (!stack.empty()) {
                            stack.pop_back();
                        }
                    }

                    if (!stack.empty()) {
                        current = stack.back().vertex;
                        pred    = stack.back().pred;
                        path.resize(stack.back().pathLength);
                    }
                    else if (!queue.empty()) {
                        current = queue.front().vertex;
                        pred    = queue.front().pred;
                        path.clear();
                    }
                }
            }
            else { // choices == 1

                if (!stack.empty() && current == stack.back().vertex)
                    stack.pop_back(); // pop preventivo (non verrà più usata per backtracking)

                const int visitedEdge = leftMostSelection(current, pred, halfEdges, adj, vertices, vertexExplored);

                if (addToPath) path.push_back(visitedEdge);
            }
        }

        if (current == start) {

            if (!path.empty()) {
                makePolygon(path, vertices, halfEdges, result);
                path.clear();
            }
        }
        else if (!stack.empty()
                 && current == stack.back().vertex
                 && path.size() > stack.back().pathLength) {

            // CUT VERTEX / PONTE: chiudo il giro interno, salto il ponte arbitrariamente
            const size_t stemLen = stack.back().pathLength;
            std::vector<int> innerLoop(path.begin() + stemLen, path.end());
            makePolygon(innerLoop, vertices, halfEdges, result);

            path.resize(stemLen); // tengo lo stelo provvisoriamente
            const int bridgeEdge = path.back();
            halfEdges[bridgeEdge].explored       = true;
            halfEdges[twin(bridgeEdge)].explored = true; // il ponte: esplorato in entrambi i sensi

            stack.pop_back();
        }
    }
}

/// Debug 1-2: stampa i vertici dedotti (Fase 1) e le half-edge/tabella di
/// adiacenza appena costruite (Fase 2), prima che l'algoritmo di ricerca
/// poligoni venga eseguito. Disattivabile commentando la chiamata in
/// generatePlanePolygons().
void debugPhase1And2(const std::vector<QPointF>& vertices,
                     const std::vector<HalfEdge>& halfEdges,
                     const std::vector<std::vector<int>>& adj)
{
    const int nV = static_cast<int>(vertices.size());

    qDebug() << "\n========== FASE 1+2: vertici dedotti ==========";
    qDebug() << "Totale vertici:" << nV;
    for (int v = 0; v < nV; v++)
        qDebug() << " V" << v << "= (" << vertices[v].x() << "," << vertices[v].y() << ")";

    qDebug() << "\n========== FASE 2: half-edge dirette (appena costruite) ==========";
    qDebug() << "Totale half-edge:" << (int)halfEdges.size();
    for (int h = 0; h < (int)halfEdges.size(); h++)
        qDebug() << " h" << h << ": V" << halfEdges[h].from << "-> V" << halfEdges[h].to
                 << " explored=" << halfEdges[h].explored;

    qDebug() << "\n========== FASE 2: tabella di adiacenza ==========";
    for (int v = 0; v < nV; v++) {
        qDebug() << " adj[V" << v << "] ha" << (int)adj[v].size() << "half-edge uscenti:";
        for (int h : adj[v])
            qDebug() << "    h" << h << "-> V" << halfEdges[h].to;
    }
}

/// Debug 3: stampa lo stato finale delle half-edge dopo Fase 3 e il
/// dettaglio di ogni poligono trovato (vertici, toEigenV/toEigenE).
/// Disattivabile commentando la chiamata in generatePlanePolygons().
void debugPhase3(const std::vector<HalfEdge>& halfEdges,
                 const std::vector<Polygon2D>& result)
{
    qDebug() << "\n========== FASE 3: stato finale delle half-edge ==========";
    for (int h = 0; h < (int)halfEdges.size(); h++)
        qDebug() << " h" << h << ": V" << halfEdges[h].from << "-> V" << halfEdges[h].to
                 << " explored=" << halfEdges[h].explored;

    qDebug() << "\n========== Poligoni trovati:" << (int)result.size() << "==========";
    for (int p = 0; p < (int)result.size(); p++) {
        qDebug() << "\n--- Poligono" << p << "---";

        qDebug() << "Vertici (ordine CCW):";
        for (int i = 0; i < (int)result[p].vertices.size(); i++)
            qDebug() << "  [" << i << "] (" << result[p].vertices[i].x()
                     << "," << result[p].vertices[i].y() << ")";

        const Eigen::MatrixXd V = result[p].toEigenV();
        qDebug() << "toEigenV() ->" << V.rows() << "x" << V.cols() << ":";
        for (int r = 0; r < V.rows(); r++)
            qDebug() << "  riga" << r << ": (" << V(r, 0) << "," << V(r, 1) << ")";

        const Eigen::MatrixXi E = result[p].toEigenE();
        qDebug() << "toEigenE() ->" << E.rows() << "x" << E.cols() << ":";
        for (int r = 0; r < E.rows(); r++)
            qDebug() << "  riga" << r << ": (" << E(r, 0) << "," << E(r, 1) << ")";
    }
}

} // namespace (anonimo)

//  generatePlanePolygons() — Inizializza le strutture dati e
//  ripete find_polygons() per ogni componente connessa.

std::vector<Polygon2D> generatePlanePolygons(const std::vector<QLineF>& lines,
                                              double epsilon)
{
    if (lines.empty()) return {};

    // FASE 1 — Deduplica vertici
    std::vector<QPointF> vertices;
    vertices.reserve(lines.size() * 2);

    struct RawEdge { int v1, v2; };
    std::vector<RawEdge> rawEdges;
    rawEdges.reserve(lines.size());

    for (const auto& line : lines) {
        const int i1 = getOrAddVertex(line.p1(), vertices, epsilon);
        const int i2 = getOrAddVertex(line.p2(), vertices, epsilon);
        if (i1 != i2) rawEdges.push_back({i1, i2});
    }
    if (rawEdges.empty()) return {};

    const int nV = static_cast<int>(vertices.size());

    // FASE 2 — Costruzione delle half-edge dirette ("booleani di esplorazione")
    // + tabella di adiacenza (invariata nella forma: per vertice, lista di
    // half-edge uscenti).
    std::vector<HalfEdge> halfEdges;
    halfEdges.reserve(rawEdges.size() * 2);

    std::vector<std::vector<int>> adj(nV);

    for (const auto& e : rawEdges) {
        const int h1 = static_cast<int>(halfEdges.size());
        halfEdges.push_back({e.v1, e.v2, false});
        adj[e.v1].push_back(h1);

        const int h2 = static_cast<int>(halfEdges.size());
        halfEdges.push_back({e.v2, e.v1, false});
        adj[e.v2].push_back(h2);
    }

    debugPhase1And2(vertices, halfEdges, adj);


    // FASE 3 — find_polygons(), ripetuto per ogni componente connessa.
    std::vector<bool> vertexExplored(nV, false);
    std::vector<Polygon2D> result;

    while (true) {
        int startVertex = -1;
        double bestX = 0.0, bestY = 0.0;

        for (int v = 0; v < nV; v++) {
           if (vertexExplored[v]) continue;

            if (startVertex == -1 ||
                vertices[v].y() < bestY ||
                (vertices[v].y() == bestY && vertices[v].x() < bestX)) {
                startVertex = v;
                bestX = vertices[v].x();
                bestY = vertices[v].y();
            }
        }

        if (startVertex == -1) break; // nessuna half-edge rimasta: finito

        runFindPolygons(startVertex, vertices, halfEdges, adj, vertexExplored, result);
    }

    debugPhase3(halfEdges, result);

    return result;
}

} // namespace PolygonBuilder
