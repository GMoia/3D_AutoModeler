#ifndef GEOMETRYUTILS_H
#define GEOMETRYUTILS_H

#include <QPointF>
#include <QLineF>
#include <vector>

/**
 * @brief Namespace funzionalità geometriche
 *
 * Namespace di pure funzionalità geomtriche/matematiche
 */
namespace GeometryUtils {

/**
 * @brief  Calcola la distanza minima tra un punto e un segmento
 *
 * @param p    Punto da cui calcolare la distanza della retta
 * @param line Linea da cui calcolare la distanza del punto
 *
 * @return Distanza minima tra punto e retta
 */

double distanceToSegment(const QPointF &p, const QLineF &line);

/**
 * @brief Calcola il punto in cui una linea in corso di disegno deve
 *        agganciarsi, applicando in ordine: snap ai vertici esistenti entro
 *        tolleranza, snap al punto di intersezione più vicino con una linea
 *        già disegnata e infine snap alle linee guida.
 * @param startPos      Punto di partenza della linea in corso di disegno
 * @param currentPos    Posizione corrente del mouse
 * @param drawnLines    Linee già presenti nella vista, candidate allo snap
 * @param snapTolerance Distanza (in unità matematiche) entro cui uno
 *                      snap viene applicato
 * @param vertGuides    Coordinate delle guide verticali
 * @param horizGuides   Coordinate delle guide orizzontali
 * @return Il punto agganciato più vicino secondo la priorità sopra
 *         descritta, oppure currentPos invariato se nessuno snap si applica
 */
QPointF calculateIntersectionSnap(const QPointF &startPos,
                                  const QPointF &currentPos,
                                  const std::vector<QLineF> &drawnLines,
                                  double snapTolerance,
                                  const std::vector<double> &vertGuides,
                                  const std::vector<double> &horizGuides);

/**
 * @brief Aggancia un punto alla guida verticale e/o orizzontale più
 *        vicina, se entro tolleranza. Le due componenti sono valutate
 *        indipendentemente: il punto può agganciarsi solo in X, solo in Y,
 *        in entrambe, o in nessuna.
 * @param currentPos      Punto da agganciare
 * @param vertGuides      Coordinate delle guide verticali candidate
 * @param horizGuides     Coordinate delle guide orizzontali candidate
 * @param snapTolerance   Distanza massima per considerare valido lo snap
 * @param outSnappedPoint [out] Punto risultante dopo l'eventuale snap
 * @return true se almeno una delle due componenti è stata agganciata
 */
bool snapToGuidelines(const QPointF &currentPos,
                      const std::vector<double> &vertGuides,
                      const std::vector<double> &horizGuides,
                      double snapTolerance,
                      QPointF &outSnappedPoint);

/**
 * @brief Test di intersezione segmento-segmento TOLLERANTE, pensato per
 * sostituire QLineF::intersects() nel caso di incroci ad angolo molto
 * stretto (tipici di curve autointersecanti disegnate a mano libera).
 *
 * Il test esatto di Qt può restituire un falso negativo in questi casi:
 * il sistema lineare 2x2 che risolve l'intersezione ha un determinante
 * che tende a zero quando le rette sono quasi parallele, amplificando
 * l'errore di arrotondamento sul punto/parametri calcolati abbastanza
 * da spingerli fuori dal range valido [0,1], anche quando l'incrocio è
 * geometricamente reale e ben all'interno di entrambi i segmenti.
 *
 * @param p1,p2           Estremi del primo segmento
 * @param p3,p4           Estremi del secondo segmento
 * @param paramTolerance  Margine di tolleranza sui parametri t,s (in [0,1])
 * @param outPoint        Punto di intersezione (clampato sul segmento reale)
 * @return                true se i segmenti si intersecano (con tolleranza)
 */
bool tolerantSegmentIntersect(const QPointF& p1, const QPointF& p2,
                              const QPointF& p3, const QPointF& p4,
                              double paramTolerance,
                              QPointF& outPoint);

}// namespace GeometryUtils

#endif // GEOMETRYUTILS_H
