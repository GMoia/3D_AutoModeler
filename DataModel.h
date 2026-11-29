#ifndef DATAMODEL_H
#define DATAMODEL_H

#include <QLineF>
#include <vector>
#include <cmath>

/**
 * @brief The DataModel class
 *
 * Classe che funge da Single Source of Truth per i dati di disegno.
 * Immagazzina in tre vettori centralizzati le linee disegnate nei vari piani di vista.
 */
class DataModel{

public:
    // Vettori centralizzati per i tre piani di vista
    std::vector<QLineF> linesFrontXY;    ///< Vettore linee piano frontale
    std::vector<QLineF> linesLateralYZ;  ///< Vettore linee piano laterale
    std::vector<QLineF> linesTopZX;      ///< Vettore linee piano "top"

    /**
     * @brief Getter coordinata X piano frontale
     * @return Vettore delle coordinate X del piano frontale
     */
    std::vector<double> getXFromFront() const;

    /**
     * @brief Getter coordinata X piano top
     * @return Vettore delle coordinate X del piano top
     */
    std::vector<double> getXFromTop() const;

    /**
     * @brief Getter coordinata Y piano frontale
     * @return Vettore delle coordinate Y del piano frontale
     */
    std::vector<double> getYFromFront() const;

    /**
     * @brief Getter coordinata Y piano laterale
     * @return Vettore delle coordinate Y del piano laterale
     */
    std::vector<double> getYFromLateral() const;

    /**
     * @brief Getter coordinata Z piano laterale
     * @return Vettore delle coordinate Z del piano laterale
     */
    std::vector<double> getZFromLateral() const;

    /**
     * @brief Getter coordinata Z piano top
     * @return Vettore delle coordinate Z del piano top
     */
    std::vector<double> getZFromTop() const;

};

#endif // DATAMODEL_H
