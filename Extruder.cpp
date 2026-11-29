#include "Extruder.h"
#include <igl/triangle/triangulate.h>
#include <utility>

namespace Extruder {

Mesh3D buildPrismFromTriangulatedCap(const Eigen::MatrixXd& V2,
                                     const Eigen::MatrixXi& F2,
                                     int nBoundary,
                                     double depthMin, double depthMax,
                                     ViewPlane plane)
{
    Mesh3D result;

    // Step 1 — validazione di ingresso
    if (V2.rows() == 0 || F2.rows() == 0 || nBoundary < 3 || depthMax <= depthMin)
        return result; // mesh vuota: input non valido

    const int nCapVerts = static_cast<int>(V2.rows()); // N_cap: include eventuali Steiner
    const int nCapTris  = static_cast<int>(F2.rows());

    // Step 2 — vertici 3D: due copie sollevate della cap
    result.V.resize(2 * nCapVerts, 3);
    for (int i = 0; i < nCapVerts; i++) {
        const double u = V2(i, 0);
        const double v = V2(i, 1);

        switch (plane) {
        case ViewPlane::Front_XY:
            // X=u, Y=v, Z=profondita'
            result.V(i, 0) = u;  result.V(i, 1) = v;  result.V(i, 2) = depthMin;
            result.V(nCapVerts+i, 0) = u;  result.V(nCapVerts+i, 1) = v;  result.V(nCapVerts+i, 2) = depthMax;
            break;

        case ViewPlane::Lateral_YZ:
            // X=profondita', Y=v, Z=u
            result.V(i, 0) = depthMin;  result.V(i, 1) = v;  result.V(i, 2) = u;
            result.V(nCapVerts+i, 0) = depthMax;  result.V(nCapVerts+i, 1) = v;  result.V(nCapVerts+i, 2) = u;
            break;

        case ViewPlane::Top_ZX:
            // X=v, Y=profondita', Z=u
            result.V(i, 0) = v;  result.V(i, 1) = depthMin;  result.V(i, 2) = u;
            result.V(nCapVerts+i, 0) = v;  result.V(nCapVerts+i, 1) = depthMax;  result.V(nCapVerts+i, 2) = u;
            break;
        }
    }

    const int nSideTris = 2 * nBoundary; // 2 triangoli per ogni edge del contorno
    result.F.resize(2 * nCapTris + nSideTris, 3);

    int row = 0;

    // Step 3a — cap superiore: stesso winding di F2 -> normale +Z
    for (int t = 0; t < nCapTris; t++) {
        result.F(row, 0) = nCapVerts + F2(t, 0);
        result.F(row, 1) = nCapVerts + F2(t, 1);
        result.F(row, 2) = nCapVerts + F2(t, 2);
        row++;
    }

    // Step 3b — cap inferiore: ordine invertito -> normale -Z
    for (int t = 0; t < nCapTris; t++) {
        result.F(row, 0) = F2(t, 0);
        result.F(row, 1) = F2(t, 2); // colonne 1<->2 scambiate: inverte la normale
        result.F(row, 2) = F2(t, 1);
        row++;
    }

    // Step 4 — pareti laterali: solo il contorno (nBoundary), non nCapVerts
    for (int i = 0; i < nBoundary; i++) {
        const int j = (i + 1) % nBoundary;

        const int bottom_i = i;
        const int bottom_j = j;
        const int top_i    = nCapVerts + i; // offset = TOTALE righe di V2, Steiner inclusi
        const int top_j    = nCapVerts + j;

        result.F(row, 0) = bottom_i;
        result.F(row, 1) = bottom_j;
        result.F(row, 2) = top_j;
        row++;

        result.F(row, 0) = bottom_i;
        result.F(row, 1) = top_j;
        result.F(row, 2) = top_i;
        row++;
    }

    // Correzione per Lateral_YZ
    if (plane == ViewPlane::Lateral_YZ) {
        for (int t = 0; t < result.F.rows(); t++)
            std::swap(result.F(t, 1), result.F(t, 2));
    }

    return result;
}

Mesh3D extrude(const Polygon2D& poly, ViewPlane plane,
                      double depthMin, double depthMax,
                      const std::string& triangulateFlags)
{
    // Step 0 — validazione di ingresso
    if (!poly.isValid() || depthMax <= depthMin)
        return Mesh3D{};

    // Step 1 — triangolazione 2D
    const Eigen::MatrixXd Vin = poly.toEigenV();
    const Eigen::MatrixXi Ein = poly.toEigenE();
    const Eigen::MatrixXd H(0, 2); // nessun buco: un solo contorno, nessuna isola interna

    Eigen::MatrixXd V2;
    Eigen::MatrixXi F2;
    igl::triangle::triangulate(Vin, Ein, H, triangulateFlags, V2, F2);

    // Step 2-4 — costruzione del prisma dalla cap triangolata
    return buildPrismFromTriangulatedCap(V2, F2,
                                         static_cast<int>(poly.vertices.size()),
                                         depthMin, depthMax, plane);
}

} // namespace Extruder