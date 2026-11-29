#ifndef EXTRUDER_H
#define EXTRUDER_H

#include "PolygonBuilder.h"
#include <Eigen/Dense>
#include <string>

/**
 * @brief Estrusione di Polygon2D in prismi 3D chiusi.
 *
 */
namespace Extruder {

/**
 * @brief Vista di provenienza del poligono 2D da estrudere.
 *
 * Determina come le coordinate locali (u,v,depth) della cap
 * triangolata vengono mappate sugli assi reali del mondo 3D (X,Y,Z).
 *
 *   Front_XY:   (u,v,depth) -> (X,Y,Z)
 *   Lateral_YZ: (u,v,depth) -> (Z,Y,X)
 *   Top_ZX:     (u,v,depth) -> (Z,X,Y)
 */

enum class ViewPlane {
    Front_XY,
    Lateral_YZ,
    Top_ZX
};

/**
 * @brief Mesh 3D triangolare grezza: coppia vertici/facce in formato
 * Eigen, lo stesso usato da igl e da tutta la pipeline di estrusione
 * e delle operazioni booleane.
 */

struct Mesh3D {
    Eigen::MatrixXd V; ///< #V x 3, vertici della mesh 3D
    Eigen::MatrixXi F; ///< #F x 3, triangoli (indici in V)

    /// Una mesh è valida se contiene almeno un vertice e un triangolo.
    bool isValid() const { return V.rows() > 0 && F.rows() > 0; }
};

/**
 * @brief Costruisce un prisma a partire da una cap 2D GIÀ
 * triangolata (V2, F2).
 *
 * Sfrutta la garanzia di igl::triangle::triangulate secondo cui i
 * vertici di input compaiono come prefisso ESATTO dell'output, nello
 * stesso ordine: le pareti laterali si costruiscono quindi per puro
 * indexing aritmetico.
 *
 * Winding (verificato algebricamente via prodotto vettoriale):
 *  - Cap superiore (z = zMax): stesso ordine di F2 -> normale +Z (esterna)
 *  - Cap inferiore (z = zMin): ordine invertito (colonne 1<->2 scambiate)
 *    -> normale -Z (esterna)
 *  - Pareti laterali: per ogni edge (i, i+1) del SOLO contorno,
 *    si crea una coppia fissa di triangoli con  normale uscente.
 *
 * @param V2         Vertici 2D della cap triangolata (M righe, M >= nBoundary)
 * @param F2         Triangoli della cap triangolata
 * @param nBoundary  Numero di vertici di SOLO bordo (= poly.vertices.size());
 *                   eventuali righe di V2 oltre questo indice sono punti di
 *                   Steiner interni, irrilevanti per le pareti laterali.
 * @param zMin       Quota della cap inferiore
 * @param zMax       Quota della cap superiore (deve essere > zMin)
 */
Mesh3D buildPrismFromTriangulatedCap(const Eigen::MatrixXd& V2,
                                     const Eigen::MatrixXi& F2,
                                     int nBoundary,
                                     double depthMin, double depthMax,
                                     ViewPlane plane);

/**
 * @brief Triangola poly e costruisce il prisma estruso nella vista indicata.
 *
 * @param poly                Poligono 2D valido (CCW)
 * @param plane               Vista di provenienza del poligono, determina
 *                            la mappatura degli assi.
 * @param depthMin, depthMax  Range di estrusione lungo l'asse locale di
 *                            profondità (depthMax > depthMin)
 * @param triangulateFlags    Flag passati a igl::triangle::triangulate.
 *                            Default "pzY": "Y" blocca i punti di Steiner
 *                            sul perimetro, richiesto dall'invariante di
 *                            buildPrismFromTriangulatedCap sui primi
 *                            nBoundary vertici; "p"/"z" sono flage standard
 *                            appesi automaticamente dal wrapper di libigl.
 */
Mesh3D extrude(const Polygon2D& poly, ViewPlane plane, double depthMin, double depthMax,
                      const std::string& triangulateFlags = "pzY");

} // namespace Extruder

#endif // EXTRUDER_H
