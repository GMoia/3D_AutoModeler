#ifndef MESHIO_H
#define MESHIO_H

#include <Eigen/Dense>
#include <string>

namespace MeshIO {

/**
 * @brief Esporta una mesh triangolare in formato OBJ.
 *
 * Formato testuale minimale, pensato per verifica visiva e
 * per l'esportazione in programmi esterni come Blender.
 *
 * @param V         #V x 3, vertici
 * @param F         #F x 3, triangoli (indici 0-based in V)
 * @param filepath  percorso del file .obj
 * @return          true se la scrittura è andata a buon fine
 */
bool exportOBJ(const Eigen::MatrixXd& V, const Eigen::MatrixXi& F,
               const std::string& filepath);

} // namespace MeshIO

#endif // MESHIO_H
