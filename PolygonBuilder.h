#ifndef POLYGONBUILDER_H
#define POLYGONBUILDER_H

#include <QLineF>
#include <QPointF>
#include <vector>
#include <Eigen/Dense>

/**
 * @brief Poligono piano chiuso con vertici ordinati in senso antiorario (CCW).
 *
 * I metodi toEigenV() e toEigenE() producono le matrici V ed E
 * richieste da igl::triangle::triangulate per ottenere la mesh base
 * su cui eseguire l'estrusione.
 */
struct Polygon2D {

    std::vector<QPointF> vertices; ///< Vertici in ordine CCW

    /// Il poligono è valido se ha almeno 3 vertici distinti
    bool isValid() const { return vertices.size() >= 3; }

    /**
     * @brief Converte i vertici in una matrice Eigen Nx2.
     *
     * @return Matrice Nx2, riga i = coordinate (x,y) del vertice i-esimo,
     *         nello stesso ordine di vertices.
     */
    Eigen::MatrixXd toEigenV() const;

    /**
     * @brief Converte gli edge in una matrice Eigen Nx2.
     *
     * @return Matrice Nx2, riga i = (i, (i+1)%N): il contorno chiuso del
     *         poligono espresso come coppie di indici in toEigenV(), con
     *         wraparound automatico sull'ultimo edge di chiusura.
     */
    Eigen::MatrixXi toEigenE() const;
};


namespace PolygonBuilder {

/**
 * @brief Estrae poligoni chiusi da un insieme non ordinato di segmenti 2D.
 *
 * Algoritmo:
 *
 *  1. **Deduplica vertici**: gli endpoint dei QLineF vengono unificati con
 *     tolleranza epsilon in un vettore globale di vertici unici.
 *
 *  2. **Half-edge dirette**: ogni segmento fisico genera due half-edge
 *     indipendenti (una per verso), ciascuna col proprio flag "esplorata".
 *     Questo permette a due facce adiacenti di condividere lo stesso
 *     spigolo fisico senza consumarsi a vicenda.
 *
 *  3. **Ricerca facce con coda + stack** (per ogni componente connessa):
 *       - Ad ogni vertice di split (grado > 2 al netto degli esplorati)
 *         si applica la regola "leftmost" (svolta più a sinistra rispetto
 *         alla direzione di arrivo) per scegliere il prossimo edge.
 *       - Una coda FIFO conserva i punti di split per riprendere
 *         l'esplorazione da lì una volta esaurito il ramo corrente.
 *       - Uno stack conserva solo la *lunghezza* del path al momento
 *         dello split. Usato per il backtracking sui vicoli ciechi.
 *       - Una regola dedicata gestisce i "cut vertex" (un dettaglio
 *         collegato al resto del disegno da un singolo segmento-ponte):
 *         il giro interno viene chiuso come poligono a parte e il ponte
 *         viene scartato.
 *
 *  4. **Filtro per area con segno**: la formula di Shoelace scarta le
 *     facce con area ≤ 0 (la faccia esterna di ogni componente, sempre
 *     percorsa in senso orario per costruzione).
 *
 * @param lines    Segmenti 2D disegnati dall'utente sulla vista
 * @param epsilon  Tolleranza per considerare due endpoint coincidenti
 *                 (in unità matematiche)
 * @return         Lista di Polygon2D validi
 */
std::vector<Polygon2D> generatePlanePolygons(const std::vector<QLineF>& lines, double epsilon = 1e-4);

} // namespace PolygonBuilder

#endif // POLYGONBUILDER_H
