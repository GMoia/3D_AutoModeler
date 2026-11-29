#include "mainwindow.h"
#include "DataModel.h"
#include "PolygonBuilder.h"
#include "Extruder.h"
#include "MeshBoolean.h"
#include "MeshIO.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QDebug>
#include <vector>

namespace {

Extruder::Mesh3D buildPlaneSolid(const std::vector<QLineF>& lines,
                                 Extruder::ViewPlane plane,
                                 double depthMin,
                                 double depthMax)
{
    auto polys = PolygonBuilder::generatePlanePolygons(lines);
    std::vector<Extruder::Mesh3D> prisms;
    for (const auto& poly : polys) {
        Extruder::Mesh3D mesh = Extruder::extrude(poly, plane, depthMin, depthMax);
        if (mesh.isValid()) {
            prisms.push_back(mesh);
        }
    }
    return MeshBoolean::unionAll(prisms);
}

int runHeadless()
{
    // Esempio minimo: un quadrato [0, 10]x[0, 10] sui tre piani per testare estrusione e booleane
    DataModel model;
    model.linesFrontXY = {
        {0.0, 0.0, 10.0, 0.0}, {10.0, 0.0, 10.0, 10.0},
        {10.0, 10.0, 0.0, 10.0}, {0.0, 10.0, 0.0, 0.0}
    };
    model.linesLateralYZ = {
        {0.0, 0.0, 10.0, 0.0}, {10.0, 0.0, 10.0, 10.0},
        {10.0, 10.0, 0.0, 10.0}, {0.0, 10.0, 0.0, 0.0}
    };
    model.linesTopZX = {
        {0.0, 0.0, 10.0, 0.0}, {10.0, 0.0, 10.0, 10.0},
        {10.0, 10.0, 0.0, 10.0}, {0.0, 10.0, 0.0, 0.0}
    };

    const double depthMin = 0.0;
    const double depthMax = 10.0;

    Extruder::Mesh3D frontSolid   = buildPlaneSolid(model.linesFrontXY,   Extruder::ViewPlane::Front_XY,   depthMin, depthMax);
    Extruder::Mesh3D lateralSolid = buildPlaneSolid(model.linesLateralYZ, Extruder::ViewPlane::Lateral_YZ, depthMin, depthMax);
    Extruder::Mesh3D topSolid     = buildPlaneSolid(model.linesTopZX,     Extruder::ViewPlane::Top_ZX,     depthMin, depthMax);

    std::vector<Extruder::Mesh3D> threeViews = { frontSolid, lateralSolid, topSolid };
    Extruder::Mesh3D finalSolid = MeshBoolean::intersectAll(threeViews);

    if (!finalSolid.isValid()) {
        qWarning() << "Headless: intersezione finale non valida";
        return 1;
    }

    if (!MeshIO::exportOBJ(finalSolid.V, finalSolid.F, "modello_finale.obj")) {
        qWarning() << "Headless: esportazione OBJ fallita";
        return 1;
    }

    qDebug() << "Headless completato: esportato modello_finale.obj";
    return 0;
}

} // namespace

int main(int argc, char *argv[])
{
    bool headless = false;
    for (int i = 1; i < argc; ++i) {
        if (qstrcmp(argv[i], "--headless") == 0) {
            headless = true;
            break;
        }
    }

    if (headless) {
        QCoreApplication app(argc, argv);
        qDebug() << "Working directory (headless):" << QDir::currentPath();
        return runHeadless();
    }

    QApplication a(argc, argv);
    qDebug() << "Working directory:" << QDir::currentPath();
    MainWindow w;
    w.show();
    return a.exec();
}