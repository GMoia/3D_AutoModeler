#include "FaceCanvas2D.h"
#include "GeometryUtils.h"
#include "DataModel.h"
#include <cmath>
#include <QPen>
#include <QDebug>

FaceCanvas2D::FaceCanvas2D(QWidget *parent) : QWidget(parent), m_plane(Front_XY) {
    // Imposta lo sfondo per le aree di disegno
    setAutoFillBackground(true);
    setPalette(QPalette(QColor(240, 240, 240)));

    // Abilita ricezione eventi da tastiera
    setFocusPolicy(Qt::StrongFocus);
}

void FaceCanvas2D::setDataModel(DataModel *model){
    m_model = model;
    m_drawnLines = getMyLines();
    update(); // Ridisegna
}

void FaceCanvas2D::setScaleFactor(float newScaleFactor){

    SCALE_FACTOR = newScaleFactor;
    update();
}

void FaceCanvas2D::setPanOffset(QPointF pan){
    m_panOffset = pan;
}

// Alla creazione dei widget, i canvas sono tutti Front_plane.
// Vengono ridisegnati quando chiamo il setter nella mainwindow.
void FaceCanvas2D::setViewPlane(ViewPlane plane) {
    m_plane = plane;
    m_drawnLines = getMyLines();
    update(); // Forza il ridisegno del widget quando cambiamo il piano
}

void FaceCanvas2D::setInteractionMode(InteractionMode mode) {
    m_mode = mode;
    // Se cambiamo modalità, resettiamo eventuali operazioni in sospeso
    m_isDrawing = false;
    m_isMoving = false;
    m_isDrawingCurve = false;
    m_freehandPoints.clear();
    update();
}

void FaceCanvas2D::setBackgroundImage(const QPixmap &pixmap){
    m_backgroundImage = pixmap;
    update();
}

float FaceCanvas2D::getScaleFactor() const{
    return SCALE_FACTOR;
}

void FaceCanvas2D::getCurrentGuidelines(std::vector<double> &vert, std::vector<double> &horiz) const {
    vert.clear();
    horiz.clear();
    if (!m_model) return;

    if (m_plane == Front_XY) {
        vert = m_model->getXFromTop();
        horiz = m_model->getYFromLateral();
    } else if (m_plane == Lateral_YZ) {
        vert = m_model->getZFromTop();
        horiz = m_model->getYFromFront();
    } else if (m_plane == Top_ZX) {
        vert = m_model->getZFromLateral();
        horiz = m_model->getXFromFront();
    }
}

void FaceCanvas2D::clearCanvas(){
    if (!m_drawnLines) return;
    m_drawnLines->clear();
    m_selectedIndex = -1;
    update();
}

void FaceCanvas2D::clearBackgroundImage(){
    m_backgroundImage = QPixmap();
    update();
}

void FaceCanvas2D::paintEvent(QPaintEvent *event) {

    if (!m_drawnLines) return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // 1. Trasforma il sistema di coordinate (di default l'origine è in alto a sinistra, con asse Y verso il basso)
    setupCoordinateSystem(painter);

    if (!m_backgroundImage.isNull()) {
        painter.save();

        // Annulla i segni negativi di setupCoordinateSystem (specchio/rotazione),
        // mantenendo SOLO la grandezza di SCALE_FACTOR (serve per lo zoom).
        double corrX = 1.0, corrY = 1.0;
        switch (m_plane) {
        case Front_XY:   corrX =  1.0; corrY = -1.0; break;
        case Lateral_YZ: corrX = -1.0; corrY = -1.0; break;
        case Top_ZX:     corrX = -1.0; corrY =  1.0; break;
        }
        painter.scale(corrX, corrY);

        // Ora il painter è orientato correttamente, ma scalato di SCALE_FACTOR.
        // Per avere dimensione nativa dell'immagine, devo avere
        // 1 pixel immagine = 1/kBaseScale
        constexpr float kBaseScale = 10.0f;
        const double localW = m_backgroundImage.width()  / kBaseScale;
        const double localH = m_backgroundImage.height() / kBaseScale;

        painter.setOpacity(m_backgroundOpacity);

        // Ancoraggio sull'origine degli assi
        QRectF destRect;
        switch (m_plane) {
        case Front_XY:
            destRect = QRectF(0, -localH, localW, localH);   // basso-sx sull'origine
            break;
        case Lateral_YZ:
            destRect = QRectF(-localW, -localH, localW, localH); // basso-dx sull'origine
            break;
        case Top_ZX:
            destRect = QRectF(-localW, 0, localW, localH);   // alto-dx sull'origine
            break;
        }

        painter.drawPixmap(destRect, m_backgroundImage, m_backgroundImage.rect());
        painter.restore(); // toglie SOLO la correzione di segno (ripristina lo stato salvato da painter.save())
    }

    // 2. Disegna la griglia di sfondo
    drawGrid(painter);

    // 3. Disegna gli assi cartesiani
    drawAxes(painter);

    // 4. Disegna linee di costruzione
    drawGuidelines(painter);

    // 5. Disegna rette dell'utente
    drawUserLines(painter);
}

void FaceCanvas2D::setupCoordinateSystem(QPainter &painter) {
    // Traslo il piano prima di applicare tutte le altre trasformazioni
    painter.translate(m_panOffset.x(), m_panOffset.y());

    int w = width();
    int h = height();

    switch(m_plane) {
    case Front_XY:
        // Origine in basso a sinistra. (h è positivo, ma sto traslando in basso)
        painter.translate(0, h);
        // Y punta in alto (per via di -SCALE_FACTOR che cambia il segno).
        painter.scale(SCALE_FACTOR, -SCALE_FACTOR);
        break;

    case Lateral_YZ:
        // Origine in basso a destra. X (che funge da Z) punta a sinistra, Y punta in alto e X a sinistra.
        painter.translate(w, h);
        painter.scale(-SCALE_FACTOR, -SCALE_FACTOR);
        break;

    case Top_ZX:
        // Origine in alto a destra. X (che funge da X) punta a sinistra, Y (che funge da Z) punta in basso e X a sinistra.
        painter.translate(w, 0);
        painter.scale(-SCALE_FACTOR, SCALE_FACTOR);
        break;
    }
}

void FaceCanvas2D::drawAxes(QPainter &painter) {

    QPointF topLeft = pixelToMath(QPointF(0, 0));
    QPointF bottomRight = pixelToMath(QPointF(width(), height()));

    int minX = std::floor(std::min(topLeft.x(), bottomRight.x()));
    int maxX = std::ceil(std::max(topLeft.x(), bottomRight.x()));
    int minY = std::floor(std::min(topLeft.y(), bottomRight.y()));
    int maxY = std::ceil(std::max(topLeft.y(), bottomRight.y()));

    // Asse orizzontale (Rosso)
    QPen redPen(Qt::red, 2);      // Imposta lo spessore a 2
    redPen.setCosmetic(true);     // BLOCCA lo spessore a 2 PIXEL reali dello schermo!
    painter.setPen(redPen);
    painter.drawLine(minX, 0, maxX, 0); // Disegna fino al limite visivo reale

    // Asse verticale (Verde)
    QPen greenPen(Qt::green, 2);
    greenPen.setCosmetic(true);
    painter.setPen(greenPen);
    painter.drawLine(0, minY, 0, maxY);
}

void FaceCanvas2D::drawGrid(QPainter &painter) {

    QPointF topLeft = pixelToMath(QPointF(0, 0));
    QPointF bottomRight = pixelToMath(QPointF(width(), height()));

    // Calcoliamo il range dinamico
    int minX = std::floor(std::min(topLeft.x(), bottomRight.x()));
    int maxX = std::ceil(std::max(topLeft.x(), bottomRight.x()));
    int minY = std::floor(std::min(topLeft.y(), bottomRight.y()));
    int maxY = std::ceil(std::max(topLeft.y(), bottomRight.y()));

    QPen gridPen(QColor(200, 200, 200), 0.0f); // Spessore 0 per impedire alla penna di scalarsi con lo zoom
    gridPen.setStyle(Qt::DashLine); // Stile tratteggiato
    painter.setPen(gridPen);

    // Disegna le linee verticali della griglia
    for (int x = minX; x <= maxX; ++x) {
        painter.drawLine(x, minY, x, maxY);
    }

    // Disegna le linee orizzontali
    for (int y = minY; y <= maxY; ++y) {
        painter.drawLine(minX, y, maxX, y);
    }
}

// Converte la posizione di un pixel in un punto con le corrette coordinate geometriche
// Necessario perchè la posizione del pixel nel widge NON è dipendente dal sistema di coordinate modificato nel painter
// Dobbiamo quindi passare valori matematici giusti al painter per disegnare correttamente le rette
QPointF FaceCanvas2D::pixelToMath(const QPointF &pos) {

    QPointF adjustedPos = pos - m_panOffset;

    double mathX = 0.0;
    double mathY = 0.0;

    switch(m_plane) {
    case Front_XY:
        mathX = adjustedPos.x() / SCALE_FACTOR;
        mathY = (height() - adjustedPos.y()) / SCALE_FACTOR;
        break;

    case Lateral_YZ:
        mathX = (width() - adjustedPos.x()) / SCALE_FACTOR;
        mathY = (height() - adjustedPos.y()) / SCALE_FACTOR;
        break;

    case Top_ZX:
        mathX = (width() - adjustedPos.x()) / SCALE_FACTOR;
        mathY = adjustedPos.y() / SCALE_FACTOR;
        break;
    }

    // Impedisco eventuali coordinate negative
    if (mathX < 0.0) mathX = 0.0;
    if (mathY < 0.0) mathY = 0.0;

    return QPointF(mathX, mathY);
}

void FaceCanvas2D::mousePressEvent(QMouseEvent *event) {

    if (!m_drawnLines) return;

    if (event->button() == Qt::MiddleButton) {
        m_isPanning = true;
        m_lastPanPos = event->position();
        setCursor(Qt::ClosedHandCursor); // Cambia l'icona del mouse
        return; // Non disegna
    }

    QPointF mathPos = pixelToMath(event->position());

    if (m_mode == Mode_Draw) {
        if (event->button() == Qt::RightButton && m_isDrawing) {
            m_isDrawing = false;
            update();
            return;
        }

        if (event->button() == Qt::LeftButton) {
            m_isDrawing = true;
            double tolerance = 5.0 / SCALE_FACTOR;
            std::vector<double> vertGuides;
            std::vector<double> horizGuides;
            getCurrentGuidelines(vertGuides, horizGuides);
            m_startPoint = GeometryUtils::calculateIntersectionSnap(mathPos, mathPos, *m_drawnLines, tolerance, vertGuides, horizGuides);
            m_currentEndPoint = m_startPoint;
            // Deseleziona eventuali linee
            m_selectedIndex = -1;
        }
    }
    else if (m_mode == Mode_Select) {
        if (event->button() == Qt::LeftButton) {
            // Cerchiamo la retta più vicina entro una tolleranza di 5 pixel
            double threshold = 5.0 / SCALE_FACTOR;
            double minDistance = threshold;
            int closestIndex = -1;

            for (int i = 0; i < static_cast<int>(m_drawnLines->size()); ++i) {
                double dist = GeometryUtils::distanceToSegment(mathPos, (*m_drawnLines)[i]);
                if (dist < minDistance) {
                    minDistance = dist;
                    closestIndex = i;
                }
            }

            m_selectedIndex = closestIndex; // -1 se non ha trovato nulla

            if (m_selectedIndex != -1) {
                m_isMoving = true;
                m_lastMousePos = mathPos;
            }
            update();
        }
    }
    else if (m_mode == Mode_Curve) {
        if (event->button() == Qt::RightButton && m_isDrawingCurve) {
            m_isDrawingCurve = false;
            m_freehandPoints.clear();
            update();
            return;
        }

        if (event->button() == Qt::LeftButton) {
            m_isDrawingCurve = true;

            double tolerance = 5.0 / SCALE_FACTOR;
            std::vector<double> vertGuides;
            std::vector<double> horizGuides;
            getCurrentGuidelines(vertGuides, horizGuides);

            // Snap solo sul punto iniziale del tratto
            QPointF snappedStart = GeometryUtils::calculateIntersectionSnap(
                mathPos, mathPos, *m_drawnLines, tolerance, vertGuides, horizGuides);

            m_freehandPoints.clear();
            m_freehandPoints.push_back(snappedStart);
        }
    }
}


void FaceCanvas2D::mouseMoveEvent(QMouseEvent *event) {

    if (!m_drawnLines) return;

    if (m_isPanning) {
        QPointF delta = event->position() - m_lastPanPos;
        m_panOffset += delta;             // Aggiunge lo spostamento
        m_lastPanPos = event->position(); // Aggiorna il punto di riferimento

        // Impedisce alla telecamera di mostrare i quadranti negativi
        switch(m_plane) {
        case Front_XY:
            if (m_panOffset.x() > 0.0)  m_panOffset.setX(0.0);  // Blocca asse Y a sinistra
            if (m_panOffset.y() < 0.0)  m_panOffset.setY(0.0);  // Blocca asse X in basso
            break;

        case Lateral_YZ:
            if (m_panOffset.x() < 0.0)  m_panOffset.setX(0.0);  // Blocca asse Y a destra
            if (m_panOffset.y() < 0.0)  m_panOffset.setY(0.0);  // Blocca asse Z in basso
            break;

        case Top_ZX:
            if (m_panOffset.x() < 0.0)  m_panOffset.setX(0.0);  // Blocca asse X a destra
            if (m_panOffset.y() > 0.0)  m_panOffset.setY(0.0);  // Blocca asse Z in alto
            break;
        }

        update();
        return;
    }

    QPointF mathPos = pixelToMath(event->position());

    if (m_mode == Mode_Draw && m_isDrawing) {
        double tolerance = 5.0 / SCALE_FACTOR;
        std::vector<double> vertGuides;
        std::vector<double> horizGuides;
        getCurrentGuidelines(vertGuides, horizGuides);
        m_currentEndPoint = GeometryUtils::calculateIntersectionSnap(m_startPoint, mathPos, *m_drawnLines, tolerance, vertGuides, horizGuides);
        update();
    }
    else if (m_mode == Mode_Select && m_isMoving && m_selectedIndex != -1) {
        // Calcola di quanto si è mosso il mouse rispetto all'ultimo frame
        QPointF delta = mathPos - m_lastMousePos;

        // Applica lo spostamento sia al punto iniziale che finale della retta selezionata
        QLineF &line = (*m_drawnLines)[m_selectedIndex];
        line.setP1(line.p1() + delta);
        line.setP2(line.p2() + delta);

        m_lastMousePos = mathPos; // Aggiorna l'ultima posizione
        update();
    }
    else if (m_mode == Mode_Curve && m_isDrawingCurve) {
        // Punti intermedi: NESSUNO snap
        m_freehandPoints.push_back(mathPos);
        update();
    }
}

void FaceCanvas2D::mouseReleaseEvent(QMouseEvent *event) {

    if (!m_drawnLines) return;

    if (event->button() == Qt::MiddleButton && m_isPanning) {
        m_isPanning = false;
        setCursor(Qt::ArrowCursor); // Torna il cursore normale
        return;
    }

    QPointF mathPos = pixelToMath(event->position());

    if (m_mode == Mode_Draw && m_isDrawing && event->button() == Qt::LeftButton) {
        m_isDrawing = false;
        double tolerance = 5.0 / SCALE_FACTOR;
        std::vector<double> vertGuides;
        std::vector<double> horizGuides;
        getCurrentGuidelines(vertGuides, horizGuides);
        m_currentEndPoint = GeometryUtils::calculateIntersectionSnap(m_startPoint, mathPos, *m_drawnLines, tolerance, vertGuides, horizGuides);

        // Evitiamo di salvare rette lunghe zero (FORSE DA TOGLIERE)
        if (m_startPoint != m_currentEndPoint) {
            QLineF newLine(m_startPoint, m_currentEndPoint);
            saveNewLines(newLine);
            emit dataChanged();

            // STAMPA DI DEBUG IN CONSOLE
            QString planeName;
            switch(m_plane) {
            case Front_XY:   planeName = "FRONT (XY)"; break;
            case Lateral_YZ: planeName = "LATERAL (YZ)"; break;
            case Top_ZX:     planeName = "TOP (ZX)"; break;
            }

            qDebug() << " [RETTA TRACCIATA] Vista:" << planeName;
            qDebug() << " P1 (Inizio):" << QString("X: %1, Y: %2").arg(newLine.p1().x()).arg(newLine.p1().y());
            qDebug() << " P2 (Fine):  " << QString("X: %1, Y: %2").arg(newLine.p2().x()).arg(newLine.p2().y());
            qDebug() << " Lunghezza:" << newLine.length();
        }
        update();
    }
    else if (m_mode == Mode_Select && m_isMoving && event->button() == Qt::LeftButton) {
        m_isMoving = false;
        emit dataChanged(); // Fine del trascinamento
    }
    else if (m_mode == Mode_Curve && m_isDrawingCurve && event->button() == Qt::LeftButton) {
        m_isDrawingCurve = false;

        // Snap sul punto finale del tratto
        double tolerance = 5.0 / SCALE_FACTOR;
        std::vector<double> vertGuides;
        std::vector<double> horizGuides;
        getCurrentGuidelines(vertGuides, horizGuides);
        QPointF snappedEnd = GeometryUtils::calculateIntersectionSnap(
            mathPos, mathPos, *m_drawnLines, tolerance, vertGuides, horizGuides);

        if (!m_freehandPoints.empty())
            m_freehandPoints.back() = snappedEnd;

        // Soglia di semplificazione relativa allo zoom, stessa convenzione
        // della tolleranza di snap (5.0/SCALE_FACTOR) già usata nel file.
        double simplifyEpsilon = 1.0 / SCALE_FACTOR;
        std::vector<QPointF> simplified = simplifyPolyline(m_freehandPoints, simplifyEpsilon);

        if (simplified.size() >= 2) {
            for (size_t i = 0; i + 1 < simplified.size(); i++) {
                QLineF segment(simplified[i], simplified[i+1]);
                if (segment.length() > 1e-4) {
                    saveNewLines(segment); // eredita automaticamente split+intersezioni
                }
            }
            emit dataChanged();
        }

        m_freehandPoints.clear();
        update();
    }
}

void FaceCanvas2D::keyPressEvent(QKeyEvent *event) {

    if (!m_drawnLines) return;

    if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace) {
        if (m_mode == Mode_Select && m_selectedIndex != -1) {

            m_drawnLines->erase(m_drawnLines->begin() + m_selectedIndex);

            m_selectedIndex = -1;
            emit dataChanged();
            update();
        }
    } else {
        // Se è un altro tasto.
        QWidget::keyPressEvent(event);
    }
}

void FaceCanvas2D::drawGuidelines(QPainter &painter){
    if (!m_model) return;

    QPen guidePen(Qt::black, 1.0, Qt::DashLine);
    guidePen.setCosmetic(true);
    painter.setPen(guidePen);

    std::vector<double> vertGuides;
    std::vector<double> horizGuides;

    // Recupero linee di costruzione
    getCurrentGuidelines(vertGuides, horizGuides);

    // Disegna le linee verticali
    for (double vg : vertGuides) {
        painter.drawLine(QPointF(vg, -99999.0), QPointF(vg, 99999.0));
    }

    // Disegna le linee orizzontali
    for (double hg : horizGuides) {
        painter.drawLine(QPointF(-99999.0, hg), QPointF(99999.0, hg));
    }
}

std::vector<QLineF> *FaceCanvas2D::getMyLines(){
    if (!m_model)
        return nullptr;

    switch (m_plane) {
    case Front_XY:
        return &m_model->linesFrontXY;
    case Lateral_YZ:
        return &m_model->linesLateralYZ;
    case Top_ZX:
        return &m_model->linesTopZX;
    }
    return nullptr;
}

void FaceCanvas2D::drawUserLines(QPainter &painter) {
    if (!m_drawnLines) return;

    QPen defaultPen(Qt::blue, 0.2 * SCALE_FACTOR);
    defaultPen.setCosmetic(true);

    QPen selectedPen(Qt::red, 0.3 * SCALE_FACTOR);
    selectedPen.setCosmetic(true);

    // Disegna tutte le rette confermate (blu)
    for (int i = 0; i < static_cast<int>(m_drawnLines->size()); ++i) {
        if (i == m_selectedIndex && m_mode == Mode_Select) {
            painter.setPen(selectedPen);
        } else {
            painter.setPen(defaultPen);
        }
        painter.drawLine((*m_drawnLines)[i]);
    }

    // Disegna la retta temporanea (arancione)
    if (m_isDrawing) {
        QPen previewPen(Qt::darkYellow, 0.2 * SCALE_FACTOR, Qt::DashLine);
        previewPen.setCosmetic(true);
        painter.setPen(previewPen);

        painter.drawLine(m_startPoint, m_currentEndPoint);
    }
    // Disegna l'anteprima della curva a mano libera in corso di tracciamento
    if (m_isDrawingCurve && m_freehandPoints.size() >= 2) {
        QPen previewPen(Qt::darkYellow, 0.2 * SCALE_FACTOR, Qt::DashLine);
        previewPen.setCosmetic(true);
        painter.setPen(previewPen);

        for (size_t i = 0; i + 1 < m_freehandPoints.size(); i++)
            painter.drawLine(m_freehandPoints[i], m_freehandPoints[i+1]);
    }
    // Evidenzia ogni endpoint di ogni segmento confermato con un
    // piccolo pallino verde, utile per debug.
    QPen dotPen(Qt::darkGreen);
    dotPen.setCosmetic(true);
    painter.setPen(dotPen);
    painter.setBrush(Qt::green);

    const double dotRadius = 2.0 / SCALE_FACTOR;
    for (const QLineF& line : *m_drawnLines) {
        painter.drawEllipse(line.p1(), dotRadius, dotRadius);
        painter.drawEllipse(line.p2(), dotRadius, dotRadius);
    }
}

void FaceCanvas2D::saveNewLines(QLineF &newLine){
    // Lista per accumulare tutti i punti di intersezione trovati sulla nuova retta
    std::vector<QPointF> intersectionPoints;

    // Lista temporanea per le nuove rette da aggiungere alla fine
    std::vector<QLineF> linesToAdd;
    std::vector<int> linesToRemove; // Indici delle rette vecchie da eliminare

    const QPointF lineStart = newLine.p1();
    const QPointF lineEnd   = newLine.p2();

    for (int i = 0; i < static_cast<int>(m_drawnLines->size()); ++i) {
        QPointF intersectPt;
        // BoundedIntersection verifica che l'intersezione avvenga sui due segmenti.
        //PRIMA:
        //if (newLine.intersects((*m_drawnLines)[i], &intersectPt) == QLineF::BoundedIntersection) {

        //DOPO
        constexpr double kParamTolerance = 0.02; // 2% oltre l'estremo esatto del segmento
        if (GeometryUtils::tolerantSegmentIntersect(newLine.p1(), newLine.p2(), (*m_drawnLines)[i].p1(), (*m_drawnLines)[i].p2(),
                                                    kParamTolerance, intersectPt)) {

            // Tolleranza epsilon per rette che si toccano solo sugli estremi
            double epsilon = 1e-4;
            QLineF existingLine = (*m_drawnLines)[i];

            bool isAtExtreme1 = QLineF(intersectPt, existingLine.p1()).length() < epsilon;
            bool isAtExtreme2 = QLineF(intersectPt, existingLine.p2()).length() < epsilon;

            if (!isAtExtreme1 && !isAtExtreme2) {
                // Segna la vecchia retta per l'eliminazione e crea le due nuove metà
                linesToRemove.push_back(i);
                linesToAdd.push_back(QLineF(existingLine.p1(), intersectPt));
                linesToAdd.push_back(QLineF(intersectPt, existingLine.p2()));
            }

            // Salva il punto di intersezione per spezzare in seguito la retta NUOVA
            intersectionPoints.push_back(intersectPt);
        }
    }

    // Rimuozione delle rette da eliminare (partendo dal fondo)
    std::sort(linesToRemove.rbegin(), linesToRemove.rend());
    for (int idx : linesToRemove) {
        m_drawnLines->erase(m_drawnLines->begin() + idx);
    }

    // Aggiunta delle rette nuove
    m_drawnLines->insert(m_drawnLines->end(), linesToAdd.begin(), linesToAdd.end());

    // Spezza e aggiunge la NUOVA retta
    if (intersectionPoints.empty()) {
        // Nessuna intersezione
        m_drawnLines->push_back(newLine);
    } else {
        // Ordiniamo i punti di intersezione in base alla distanza dal punto di partenza della nuova retta
        std::sort(intersectionPoints.begin(), intersectionPoints.end(),
                  [lineStart](const QPointF& a, const QPointF& b) {
                      return QLineF(lineStart, a).length() < QLineF(lineStart, b).length();
                  });

        // Rimuoviamo duplicati causati da intersezioni multiple nello stesso punto
        auto last = std::unique(intersectionPoints.begin(), intersectionPoints.end(),
                                [](const QPointF& a, const QPointF& b) {
                                    return QLineF(a, b).length() < 1e-4; // Epsilon
                                });
        intersectionPoints.erase(last, intersectionPoints.end());

        // Creazione segmenti della nuova retta
        QPointF currentStart = lineStart;
        for (const QPointF& pt : intersectionPoints) {
            // Evitiamo segmenti nulli
            if (QLineF(currentStart, pt).length() > 1e-4) {
                m_drawnLines->push_back(QLineF(currentStart, pt));
            }
            currentStart = pt;
        }

        if (QLineF(currentStart, lineEnd).length() > 1e-4) {
            m_drawnLines->push_back(QLineF(currentStart, lineEnd));
        }
    }
}

void FaceCanvas2D::simplifyPolylineRecursive(const std::vector<QPointF>& points,
                                             int startIdx, int endIdx,
                                             double epsilon,
                                             std::vector<bool>& keep) const
{
    if (endIdx <= startIdx + 1) return; // nessun punto intermedio da valutare

    QLineF baseline(points[startIdx], points[endIdx]);
    double maxDist = 0.0;
    int maxIdx = -1;

    for (int i = startIdx + 1; i < endIdx; i++) {
        double dist = GeometryUtils::distanceToSegment(points[i], baseline);
        if (dist > maxDist) {
            maxDist = dist;
            maxIdx = i;
        }
    }

    if (maxDist > epsilon) {
        keep[maxIdx] = true;
        simplifyPolylineRecursive(points, startIdx, maxIdx, epsilon, keep);
        simplifyPolylineRecursive(points, maxIdx, endIdx, epsilon, keep);
    }
    // altrimenti: tutti i punti intermedi restano scartati (default false)
}

std::vector<QPointF> FaceCanvas2D::simplifyPolyline(const std::vector<QPointF>& points, double epsilon) const
{
    if (points.size() < 3) return points; // nulla da semplificare

    std::vector<bool> keep(points.size(), false);
    keep.front() = true;
    keep.back()  = true;

    simplifyPolylineRecursive(points, 0, static_cast<int>(points.size()) - 1, epsilon, keep);

    std::vector<QPointF> result;
    for (size_t i = 0; i < points.size(); i++)
        if (keep[i]) result.push_back(points[i]);

    return result;
}
