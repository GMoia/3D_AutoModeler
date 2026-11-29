#include "GeometryUtils.h"
#include <cmath>

namespace GeometryUtils {

double distanceToSegment(const QPointF &p, const QLineF &line) {
    QPointF v = line.p1();
    QPointF w = line.p2();

    double length = (v.x() - w.x())*(v.x() - w.x()) + (v.y() - w.y())*(v.y() - w.y()); // line.lenghth()

    if (length == 0.0)
        return QLineF(p, v).length(); // Il segmento è un punto singolo

    // QPointF::dotProduct(p - v, w - v) / length è:
    // < 0 se la proiezione giace prima del segmento
    // > 1 se oltre il segmento, altrimenti è compreso nell'intervallo [0,1].
    // Forzo questo valore ad essere compreso tra 0 e 1.
    double t = std::max(0.0, std::min(1.0, QPointF::dotProduct(p - v, w - v) / length));
    QPointF projection = v + t * (w - v);

    return QLineF(p, projection).length();
}

QPointF calculateIntersectionSnap(const QPointF &startPos, const QPointF &currentPos,
                                  const std::vector<QLineF> &drawnLines,
                                  double snapTolerance,
                                  const std::vector<double> &vertGuides,
                                  const std::vector<double> &horizGuides) {

    // Aggancio vertice inziale, prima del calcolo dell'intersezione.
    for (const QLineF &drawnLine : drawnLines) {
        if (QLineF(currentPos, drawnLine.p1()).length() < snapTolerance) return drawnLine.p1();
        if (QLineF(currentPos, drawnLine.p2()).length() < snapTolerance) return drawnLine.p2();
    }

    QLineF currentLine(startPos, currentPos);
    QPointF closestIntersection;
    double minDistance = 999999.0; // Numero molto grande per l'inizializzazione
    bool foundIntersection = false;

    for (const QLineF &drawnLine : drawnLines) {
        QPointF intersectPoint;

        // Verifica se si intersecano come segmenti limitati (BoundedIntersection)
        if (currentLine.intersects(drawnLine, &intersectPoint) == QLineF::BoundedIntersection) {

            // Calcola la distanza dal punto di partenza all'intersezione
            double dist = QLineF(startPos, intersectPoint).length();

            // Controllo extra per prevenire che il disegno fallisca
            // se parto da una retta già esistente
            if (dist < 0.001) {
                continue;
            }

            // Se l'intersezione tra le rette dista meno di 5 pixel da uno degli estremi
            // impostiamo come punto di intersezione quell'estremo
            if (QLineF(intersectPoint, drawnLine.p1()).length() < snapTolerance) {
                intersectPoint = drawnLine.p1();
            }
            else if (QLineF(intersectPoint, drawnLine.p2()).length() < snapTolerance) {
                intersectPoint = drawnLine.p2();
            }

            // Se è l'intersezione più vicina che abbiamo trovato finora, la memorizziamo
            if (dist < minDistance) {
                minDistance = dist;
                closestIntersection = intersectPoint;
                foundIntersection = true;
            }
        }
    }

    // Se intersecato una retta, restituiamo il punto di intersezione.
    // Altrimenti, restituiamo la posizione normale del mouse.
    if (foundIntersection) {
        return closestIntersection;
    }

    // Snap su rette di costruzione
    QPointF guideSnapPoint;
    if (snapToGuidelines(currentPos, vertGuides, horizGuides, snapTolerance, guideSnapPoint)) {
        return guideSnapPoint;
    }

    // Nessuno snap
    return currentPos;
}

bool snapToGuidelines(const QPointF &currentPos,
                      const std::vector<double> &vertGuides,
                      const std::vector<double> &horizGuides,
                      double snapTolerance,
                      QPointF &outSnappedPoint)
{
    outSnappedPoint = currentPos;
    bool snappedX = false;
    bool snappedY = false;

    double minXDist = snapTolerance;
    double minYDist = snapTolerance;

    // Cerca la guida verticale più vicina
    for (double gx : vertGuides) {
        double dist = std::abs(currentPos.x() - gx);
        if (dist < minXDist) {
            minXDist = dist;
            outSnappedPoint.setX(gx);
            snappedX = true;
        }
    }

    // Cerca la guida orizzontale più vicina
    for (double gy : horizGuides) {
        double dist = std::abs(currentPos.y() - gy);
        if (dist < minYDist) {
            minYDist = dist;
            outSnappedPoint.setY(gy);
            snappedY = true;
        }
    }

    // Ritorna true lo snap è avvenuto
    return snappedX || snappedY;
}

bool tolerantSegmentIntersect(const QPointF& p1, const QPointF& p2,
                              const QPointF& p3, const QPointF& p4,
                              double paramTolerance,
                              QPointF& outPoint)
{
    const double d1x = p2.x() - p1.x(), d1y = p2.y() - p1.y();
    const double d2x = p4.x() - p3.x(), d2y = p4.y() - p3.y();

    const double denom = d1x * d2y - d1y * d2x;

    // Rette quasi parallele: nessuna intersezione univoca calcolabile.
    if (std::abs(denom) < 1e-12) return false;

    const double diffx = p3.x() - p1.x(), diffy = p3.y() - p1.y();

    double t = (diffx * d2y - diffy * d2x) / denom;
    double s = (diffx * d1y - diffy * d1x) / denom;

    if (t < -paramTolerance || t > 1.0 + paramTolerance) return false;
    if (s < -paramTolerance || s > 1.0 + paramTolerance) return false;

    // Clamping: se la tolleranza ha accettato un parametro leggermente
    // fuori [0,1], il punto restituito deve comunque giacere SUL
    // segmento reale.
    t = std::max(0.0, std::min(1.0, t));

    outPoint = QPointF(p1.x() + t * d1x, p1.y() + t * d1y);
    return true;
}

} // end of namespace GeometryUtils
