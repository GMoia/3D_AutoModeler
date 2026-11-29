#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "PolygonBuilder.h"
#include "Extruder.h"
#include "MeshIO.h"
#include "MeshBoolean.h"

#include <QActionGroup>
#include <QFileDialog>
#include <QInputDialog>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Passo a ogni piano l'indirizzo di memoria del proprio vettore
    ui->front_view_XY->setDataModel(&m_model);
    ui->lateral_view_YZ->setDataModel(&m_model);
    ui->top_view_ZX->setDataModel(&m_model);

    // Setto prospettiva corretta per ogni piano
    ui->front_view_XY->setViewPlane(FaceCanvas2D::Front_XY);
    ui->lateral_view_YZ->setViewPlane(FaceCanvas2D::Lateral_YZ);
    ui->top_view_ZX->setViewPlane(FaceCanvas2D::Top_ZX);

    connect(ui->front_view_XY, &FaceCanvas2D::dataChanged, this, &MainWindow::updateAllViews);
    connect(ui->lateral_view_YZ, &FaceCanvas2D::dataChanged, this, &MainWindow::updateAllViews);
    connect(ui->top_view_ZX, &FaceCanvas2D::dataChanged, this, &MainWindow::updateAllViews);

    QActionGroup *modeGroup = new QActionGroup(this);
    modeGroup->addAction(ui->actionDraw);
    modeGroup->addAction(ui->actionSelect);
    modeGroup->addAction(ui->actionDraw_Curve);
    modeGroup->setExclusive(true);

    ui->actionDraw->setChecked(true);
    on_actionDraw_triggered();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_actionFull_screen_triggered(){
    toggleViewFullScreen();
}

void MainWindow::toggleViewFullScreen(){
    QGridLayout* grid = qobject_cast<QGridLayout*>(ui->centralwidget->layout());
    if (!grid) return;

    if (!m_isViewFullScreen) {
        const int idx = grid->indexOf(ui->render_window);
        if (idx != -1)
            grid->getItemPosition(idx, &m_glOriginalRow, &m_glOriginalCol,
                                  &m_glOriginalRowSpan, &m_glOriginalColSpan);

        ui->front_view_XY->hide();
        ui->lateral_view_YZ->hide();
        ui->top_view_ZX->hide();

        if (ui->toolBar->isVisible())
            ui->toolBar->hide();

        // Il widget si espande per occupare tutto lo spazio
        grid->addWidget(ui->render_window, 0, 0, 2, 2);

        showFullScreen();
        m_isViewFullScreen = true;
    }
    else {
        showNormal();

        ui->toolBar->show();

        ui->front_view_XY->show();
        ui->lateral_view_YZ->show();
        ui->top_view_ZX->show();

        grid->addWidget(ui->render_window, m_glOriginalRow, m_glOriginalCol,
                        m_glOriginalRowSpan, m_glOriginalColSpan);

        m_isViewFullScreen = false;
    }
}

void MainWindow::deleteAllImages(){
    ui->front_view_XY->clearBackgroundImage();
    ui->lateral_view_YZ->clearBackgroundImage();
    ui->top_view_ZX->clearBackgroundImage();
}

void MainWindow::deleteAllLines(){
    ui->front_view_XY->clearCanvas();
    ui->lateral_view_YZ->clearCanvas();
    ui->top_view_ZX->clearCanvas();
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape && m_isViewFullScreen) {
        toggleViewFullScreen();
        return;
    }

    QMainWindow::keyPressEvent(event);
}

void MainWindow::on_actionDraw_triggered(){
    ui->front_view_XY->setInteractionMode(FaceCanvas2D::Mode_Draw);
    ui->lateral_view_YZ->setInteractionMode(FaceCanvas2D::Mode_Draw);
    ui->top_view_ZX->setInteractionMode(FaceCanvas2D::Mode_Draw);
}


void MainWindow::on_actionSelect_triggered(){
    ui->front_view_XY->setInteractionMode(FaceCanvas2D::Mode_Select);
    ui->lateral_view_YZ->setInteractionMode(FaceCanvas2D::Mode_Select);
    ui->top_view_ZX->setInteractionMode(FaceCanvas2D::Mode_Select);
}

void MainWindow::on_actionDraw_Curve_triggered(){
    ui->front_view_XY->setInteractionMode(FaceCanvas2D::Mode_Curve);
    ui->lateral_view_YZ->setInteractionMode(FaceCanvas2D::Mode_Curve);
    ui->top_view_ZX->setInteractionMode(FaceCanvas2D::Mode_Curve);
}

void MainWindow::on_actionSave_Object_triggered(){

    const double depthMin = 0.0;
    const double depthMax = 100.0;

    // Helper locale: estrae poligoni, estrude ciascuno nella vista indicata,
    // unisce i prismi risultanti in un unico solido.
    auto processView = [&](const std::vector<QLineF>& lines,
                           Extruder::ViewPlane plane,
                           const QString& label) -> Extruder::Mesh3D
    {
        auto polys = PolygonBuilder::generatePlanePolygons(lines);
        qDebug() << "\n==========" << label << ":" << polys.size() << "poligoni ==========";

        std::vector<Extruder::Mesh3D> prisms;
        for (size_t i = 0; i < polys.size(); i++) {
            Extruder::Mesh3D mesh = Extruder::extrude(polys[i], plane, depthMin, depthMax);
            if (mesh.isValid())
                prisms.push_back(mesh);
            else
                qDebug() << "  Poligono" << i << ": estrusione fallita, scartato";
        }

        Extruder::Mesh3D solid = MeshBoolean::unionAll(prisms);
        if (solid.isValid())
            qDebug() << " " << label << "solido:" << solid.V.rows() << "vertici,"
                     << solid.F.rows() << "triangoli";
        else
            qDebug() << " " << label << ": nessun solido valido prodotto";

        return solid;
    };

    Extruder::Mesh3D frontSolid   = processView(m_model.linesFrontXY,   Extruder::ViewPlane::Front_XY,   "FRONT");
    Extruder::Mesh3D lateralSolid = processView(m_model.linesLateralYZ, Extruder::ViewPlane::Lateral_YZ, "LATERAL");
    Extruder::Mesh3D topSolid     = processView(m_model.linesTopZX,     Extruder::ViewPlane::Top_ZX,     "TOP");

    // Export separato delle tre viste
    if (frontSolid.isValid())
        MeshIO::exportOBJ(frontSolid.V, frontSolid.F, "front_solid.obj");

    if (lateralSolid.isValid())
        MeshIO::exportOBJ(lateralSolid.V, lateralSolid.F, "lateral_solid.obj");

    if (topSolid.isValid())
        MeshIO::exportOBJ(topSolid.V, topSolid.F, "top_solid.obj");

    qDebug() << "\nEsportazione completata: front_solid.obj, lateral_solid.obj, top_solid.obj";

    qDebug() << "\n========== Intersezione finale ==========";

    std::vector<Extruder::Mesh3D> threeViews = { frontSolid, lateralSolid, topSolid };
    Extruder::Mesh3D finalSolid = MeshBoolean::intersectAll(threeViews);

    if (finalSolid.isValid()) {
        qDebug() << "Solido finale:" << finalSolid.V.rows() << "vertici,"
                 << finalSolid.F.rows() << "triangoli";
        if (MeshIO::exportOBJ(finalSolid.V, finalSolid.F, "modello_finale.obj"))
            qDebug() << "Esportato in: modello_finale.obj";
        else
            qDebug() << "ERRORE: esportazione OBJ fallita";

        ui->render_window->setMesh(finalSolid.V, finalSolid.F);

    } else {
        qDebug() << "Intersezione vuota o fallita: nessun modello_finale.obj prodotto";
    }
}

void MainWindow::on_actionZoom_plus_triggered(){
    float scale_fact = ui->front_view_XY->getScaleFactor();
    scale_fact *= 1.2f;

    if (scale_fact >= 100.0f) {
        scale_fact = 100.0f; // Limite massimo di zoom
        ui->actionZoom_plus->setEnabled(false);
    }

    ui->front_view_XY->setScaleFactor(scale_fact);
    ui->lateral_view_YZ->setScaleFactor(scale_fact);
    ui->top_view_ZX->setScaleFactor(scale_fact);

    if(!ui->actionZoom_minus->isEnabled())
        ui->actionZoom_minus->setEnabled(true);

    qDebug() << "Fattore di scala aumentato a:" << scale_fact;
}


void MainWindow::on_actionZoom_minus_triggered(){
    float scale_fact = ui->front_view_XY->getScaleFactor();
    scale_fact /= 1.2f;

    if (scale_fact <= 2.0f) {
        scale_fact = 2.0f; // Limite minimo di zoom
        ui->actionZoom_minus->setEnabled(false);
    }

    ui->front_view_XY->setScaleFactor(scale_fact);
    ui->lateral_view_YZ->setScaleFactor(scale_fact);
    ui->top_view_ZX->setScaleFactor(scale_fact);

    if(!ui->actionZoom_plus->isEnabled())
        ui->actionZoom_plus->setEnabled(true);

    qDebug() << "Fattore di scala diminuito a: " << scale_fact;
}


void MainWindow::on_actionZoom_Reset_triggered(){

    ui->front_view_XY->setPanOffset(QPointF(0.0,0.0));
    ui->lateral_view_YZ->setPanOffset(QPointF(0.0,0.0));
    ui->top_view_ZX->setPanOffset(QPointF(0.0,0.0));

    ui->front_view_XY->setScaleFactor(10.0f);
    ui->lateral_view_YZ->setScaleFactor(10.0f);
    ui->top_view_ZX->setScaleFactor(10.0f);

    if(!ui->actionZoom_plus->isEnabled())
        ui->actionZoom_plus->setEnabled(true);

    if(!ui->actionZoom_minus->isEnabled())
        ui->actionZoom_minus->setEnabled(true);

    qDebug() << "Fattore di scala resettato a 10 ";
}

void MainWindow::updateAllViews(){
    ui->front_view_XY->update();
    ui->lateral_view_YZ->update();
    ui->top_view_ZX->update();
}


void MainWindow::on_actionLoad_Background_triggered(){
    const QString path = QFileDialog::getOpenFileName(this,
                                                      "Seleziona immagine di sfondo", QString(),
                                                      "Immagini (*.png *.jpg *.jpeg *.bmp)");

    if (path.isEmpty()) return; // utente ha annullato

    QPixmap pixmap(path);
    if (pixmap.isNull()) {
        qDebug() << "Impossibile caricare l'immagine:" << path;
        return;
    }

    bool ok = false;
    const QStringList canvasNames = { "Front (XY)", "Lateral (YZ)", "Top (ZX)" };
    const QString chosen = QInputDialog::getItem(this,
                                                 "Scegli il canvas", "Applica l'immagine a:",
                                                 canvasNames, 0, false, &ok);

    if (!ok) return; // utente ha annullato

    if (chosen == canvasNames[0])
        ui->front_view_XY->setBackgroundImage(pixmap);
    else if (chosen == canvasNames[1])
        ui->lateral_view_YZ->setBackgroundImage(pixmap);
    else
        ui->top_view_ZX->setBackgroundImage(pixmap);
}


void MainWindow::on_actionDelete_triggered(){
    bool ok = false;
    const QStringList canvasNames = { "Front (XY)", "Lateral (YZ)", "Top (ZX)", "Tutti" };
    const QString chosen = QInputDialog::getItem(this,
                                                 "Scegli il canvas", "Cancella le linee di:",
                                                 canvasNames, 0, false, &ok);

    if (!ok) return; // utente ha annullato

    if (chosen == canvasNames[0])
        ui->front_view_XY->clearCanvas();
    else if (chosen == canvasNames[1])
        ui->lateral_view_YZ->clearCanvas();
    else if (chosen == canvasNames[2])
        ui->top_view_ZX->clearCanvas();
    else
        deleteAllLines();

    updateAllViews();
}


void MainWindow::on_actionClear_background_image_triggered(){

    bool ok = false;
    const QStringList canvasNames = { "Front (XY)", "Lateral (YZ)", "Top (ZX)", "Tutti" };
    const QString chosen = QInputDialog::getItem(this,
                                                 "Scegli il canvas", "Cancella l'immagine di:",
                                                 canvasNames, 0, false, &ok);

    if (!ok) return; // utente ha annullato

    if (chosen == canvasNames[0])
        ui->front_view_XY->clearBackgroundImage();
    else if (chosen == canvasNames[1])
        ui->lateral_view_YZ->clearBackgroundImage();
    else if (chosen == canvasNames[2])
        ui->top_view_ZX->clearBackgroundImage();
    else
        deleteAllImages();
}


