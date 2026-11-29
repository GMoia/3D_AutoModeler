#ifndef MESHBOOLEAN_H
#define MESHBOOLEAN_H

#include "Extruder.h"
#include <vector>

/**
 * @brief Namespace custom per operazioni booleane su più mesh 3D.
 */
namespace MeshBoolean {

/**
 * @brief Unisce una lista di mesh 3D in un singolo solido tramite
 * unioni booleane sequenziali (igl::copyleft::cgal::mesh_boolean).
 *
 * @param meshes  Lista di mesh da unire
 *
 * @return        Mesh risultante; mesh vuota se non ci sono mesh valide
 *                in input o se una delle operazioni booleane fallisce.
 */
Extruder::Mesh3D unionAll(const std::vector<Extruder::Mesh3D>& meshes);

/**
 * @brief Interseca una lista di mesh 3D in un singolo solido tramite
 * intersezioni booleane sequenziali (igl::copyleft::cgal::mesh_boolean).
 *
 * @param meshes  Lista di mesh da intersecare
 *
 * @return        Mesh risultante. Un risultato VUOTO ma valido (isValid()
 *                false con 0 righe) è un esito matematicamente legittimo:
 *                significa che i solidi in ingresso non hanno una regione
 *                3D in comune.
 */
Extruder::Mesh3D intersectAll(const std::vector<Extruder::Mesh3D>& meshes);

} // namespace MeshBoolean

#endif // MESHBOOLEAN_H
