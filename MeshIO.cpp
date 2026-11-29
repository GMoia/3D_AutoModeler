#include "MeshIO.h"
#include <fstream>

namespace MeshIO {

bool exportOBJ(const Eigen::MatrixXd& V, const Eigen::MatrixXi& F,
               const std::string& filepath)
{
    if (V.rows() == 0 || F.rows() == 0)
        return false;

    std::ofstream file(filepath);

    if (!file.is_open())
        return false;

    file << "# Mesh esportata — " << V.rows() << " vertici, "
         << F.rows() << " triangoli\n";

    for (int i = 0; i < V.rows(); i++)
        file << "v " << V(i,0) << " " << V(i,1) << " " << V(i,2) << "\n";

    for (int i = 0; i < F.rows(); i++)
        // +1 su ogni indice
        file << "f " << F(i,0)+1 << " " << F(i,1)+1 << " " << F(i,2)+1 << "\n";

    return true;
}

} // namespace MeshIO