#include "MeshBoolean.h"
#include <igl/copyleft/cgal/mesh_boolean.h>
#include <igl/MeshBooleanType.h>

namespace MeshBoolean {

Extruder::Mesh3D unionAll(const std::vector<Extruder::Mesh3D>& meshes){
    std::vector<const Extruder::Mesh3D*> valid;
    for (const auto& m : meshes)
        if (m.isValid())
            valid.push_back(&m);

    if (valid.empty())
        return Extruder::Mesh3D{};

    // Primo elemento come base: nessuna operazione booleana necessaria
    // per un singolo input.
    Extruder::Mesh3D result = *valid[0];

    for (size_t i = 1; i < valid.size(); i++) {
        Eigen::MatrixXd VC;
        Eigen::MatrixXi FC;

        const bool ok = igl::copyleft::cgal::mesh_boolean(
            result.V, result.F,
            valid[i]->V, valid[i]->F,
            igl::MESH_BOOLEAN_TYPE_UNION,
            VC, FC);

        if (!ok) {
            // Fallimento: mantiene il risultato parziale accumulato
            // fino a quel punto.
            break;
        }

        result.V = VC;
        result.F = FC;
    }

    return result;
}

Extruder::Mesh3D intersectAll(const std::vector<Extruder::Mesh3D>& meshes){
    std::vector<const Extruder::Mesh3D*> valid;
    for (const auto& m : meshes)
        if (m.isValid()) valid.push_back(&m);

    if (valid.empty()) return Extruder::Mesh3D{};

    Extruder::Mesh3D result = *valid[0];

    for (size_t i = 1; i < valid.size(); i++) {
        Eigen::MatrixXd VC;
        Eigen::MatrixXi FC;

        const bool ok = igl::copyleft::cgal::mesh_boolean(
            result.V, result.F,
            valid[i]->V, valid[i]->F,
            igl::MESH_BOOLEAN_TYPE_INTERSECT,
            VC, FC);

        if (!ok) {
            // Fallimento: mantiene il risultato parziale accumulato
            // fino a quel punto.
            break;
        }

        result.V = VC;
        result.F = FC;

        if (!result.isValid()) {
            // Intersezione geometricamente vuota: esito VALIDO.
            break;
        }
    }

    return result;
}

} // namespace MeshBoolean