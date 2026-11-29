#ifndef FACECANVAS2D_H
#define FACECANVAS2D_H

#include <QWidget>
#include <QPainter>

#include <QMouseEvent>
#include <QKeyEvent>
#include <QLineF>
#include <QPixmap>
#include <vector>

class DataModel;

class FaceCanvas2D : public QWidget {
    Q_OBJECT

public:
    // Definizione dei tre viewplane
    enum ViewPlane {
        Front_XY,   // Origine Basso-Sinistra
        Lateral_YZ, // Origine Basso-Destra
        Top_ZX      // Origine Alto-Destra
    };

    /**
    * @brief Modalità di interazione del canvas col mouse.
    *
    * Mode_Draw:       Disegno di segmenti dritti
    * Mode_Select:     Selezione/spostamento/cancellazione di linee esistenti
    * Mode_Curve:      Disegno a mano libera, campionato e semplificato in
    *                  segmenti dritti.
    */
    enum InteractionMode { Mode_Draw, Mode_Select, Mode_Curve };

    /**
     * @brief Costruisce il canvas con sfondo grigio chiaro e focus da tastiera
     * abilitato (necessario per intercettare Canc/Backspace in Mode_Select).
     */
    explicit FaceCanvas2D(QWidget *parent = nullptr);

    /**
     * @brief Collega il canvas al modello dati condiviso e aggiorna il
     * puntatore alle linee della vista corrente.
     * @param model Puntatore al DataModel condiviso tra i tre canvas
     */
    void setDataModel(DataModel* model);

    /**
     * @brief Imposta il fattore di zoom e forza il ridisegno.
     * @param newScaleFactor Nuovo fattore di scala (1 unità matematica =
     *        newScaleFactor pixel)
     */
    void setScaleFactor(float newScaleFactor);

    /**
     * @brief Imposta l'offset di trascinamento (pan) della vista, in pixel.
     * @param pan Nuovo offset
     */
    void setPanOffset(QPointF pan);

    /**
     * @brief Assegna il piano di vista al widget e aggiorna il puntatore
     * alle linee corrispondenti in DataModel.
     * @param plane Piano di vista (Front_XY, Lateral_YZ o Top_ZX)
     */
    void setViewPlane(ViewPlane plane);

    /**
     * @brief Cambia la modalità di interazione attiva, azzerando qualunque
     * operazione in sospeso per evitare stati incoerenti al cambio modalità.
     * @param mode Nuova modalità
     */
    void setInteractionMode(InteractionMode mode);

    /**
     * @brief Imposta l'immagine di sfondo del canvas e forza il ridisegno.
     * Disegnata in trasparenza, ancorata e scalata secondo l'origine degli assi della vista corrente.
     * @param pixmap Immagine da usare come sfondo
     */
    void setBackgroundImage(const QPixmap& pixmap);

    /**
     * @brief Restituisce il fattore di scala corrente.
     * @return Valore attuale di SCALE_FACTOR
     */
    float getScaleFactor() const;

    /**
     * @brief Recupera le linee di costruzione per la vista corrente,
     * derivate dalle coordinate condivise disegnate sulle ALTRE due viste.
     * @param vert  [out] Coordinate delle guide verticali
     * @param horiz [out] Coordinate delle guide orizzontali
     */
    void getCurrentGuidelines(std::vector<double> &vert, std::vector<double> &horiz) const;

    /**
     * @brief Cancella tutte le linee disegnate nella vista corrente e
     * deseleziona l'eventuale linea attiva.
     */
    void clearCanvas();

    /**
     * @brief Rimuove l'immagine di sfondo e forza il ridisegno.
     */
    void clearBackgroundImage();

protected:

    /**
     * @brief Ridisegna il canvas: sfondo immagine, sistema di coordinate,
     * griglia, assi, linee guida, linee utente confermate e anteprima
     * dell'operazione di disegno/curva in corso.
     */
    void paintEvent(QPaintEvent *event) override;

    // Override eventi del mouse
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

    // Override eventi da tastiera
    void keyPressEvent(QKeyEvent *event) override;

signals:
    /**
     * @brief Emesso ogni volta che la geometria disegnata cambia.
     * Collegato in MainWindow per ridisegnare tutti e tre i canvas, poichè una
     * modifica su una vista può alterare le guide mostrate sulle altre.
     */
    void dataChanged();

private:
    ViewPlane m_plane;                  ///< Tipo di piano
    InteractionMode m_mode = Mode_Draw; ///< Modalità d'interazione
    float SCALE_FACTOR = 10.0f;         ///< Fattore di scala (1 unità matematica = 1 pixel * SCALE_FACTOR)

    DataModel* m_model = nullptr;       ///< Puntatore al modello globale

    /**
     * @brief Disegna le linee guida recuperate da getCurrentGuidelines(), estese per l'intera area visibile.
     * @param painter Painter già configurato col sistema di coordinate attivo
     */
    void drawGuidelines(QPainter &painter);    //Funzione helper per il rendering delle guide

    /**
     * @brief Restituisce il puntatore al vettore di linee in DataModel
     * corrispondente al piano di vista corrente (m_plane).
     * @return Puntatore al vettore linee, o nullptr se m_model non è impostato
     */
    std::vector<QLineF>* getMyLines();         ///< Getter linee

    // Variabili per il disegno
    bool m_isDrawing = false;           ///< Flag per sapere se il tasto sinistro è premuto
    QPointF m_startPoint;               ///< Punto in cui ho cliccato
    QPointF m_currentEndPoint;          ///< Punto in cui si trova il mouse mentre trascino

    std::vector<QLineF> *m_drawnLines = nullptr;  ///< Lista di tutte le rette disegnate

    // Variabili per il disegno a mano libera
    std::vector<QPointF> m_freehandPoints;  ///< Campioni grezzi del tratto in corso
    bool m_isDrawingCurve = false;          ///< Indicatore disegno curvilineo

    // Variabili per la Selezione
    int m_selectedIndex = -1;        ///< Indice della retta selezionata (-1 se nessuna)
    bool m_isMoving = false;         ///< Flag per sapere se stiamo trascinando
    QPointF m_lastMousePos;          ///< Ultima posizione del mouse

    // Variabili per lo spostamento della visuale
    QPointF m_panOffset = QPointF(0.0, 0.0); ///< Offset globale della telecamera in pixel
    bool m_isPanning = false;                ///< Flag trascinamento in corso
    QPointF m_lastPanPos;                    ///< Ultima posizione del mouse

    // Variabili per immagine di sfondo
    QPixmap m_backgroundImage;       ///< Immagine di background
    qreal m_backgroundOpacity = 0.4; ///< trasparenza per non intralciare il disegno

    // Funzioni helper creazione piano cartesiano

    /**
     * @brief Applica al painter la trasformazione pan + scala + origine
     * specifica della vista corrente, in modo che le coordinate matematiche
     * disegnate successivamente vengano posizionate correttamente sullo schermo.
     * @param painter Painter su cui applicare la trasformazione
     */
    void setupCoordinateSystem(QPainter &painter);
    /**
     * @brief Disegna gli assi cartesiani (rosso orizzontale, verde
     * verticale) estesi per l'intera area visibile della vista corrente.
     * @param painter Painter già configurato col sistema di coordinate attivo
     */
    void drawAxes(QPainter &painter);
    /**
     * @brief Disegna la griglia di sfondo tratteggiata, con spaziatura di
     * un'unità matematica, limitata all'area effettivamente visibile.
     * @param painter Painter già configurato col sistema di coordinate attivo
     */
    void drawGrid(QPainter &painter);

    // Funzioni helper per il disegno

    /**
     * @brief Converte una posizione in pixel del widget nella corrispondente
     * coordinata matematica della vista corrente, tenendo conto di pan,
     * scala e origine specifica del piano. Le coordinate risultanti sono
     * sempre a valori non negativi.
     * @param pos Posizione in pixel (coordinate del widget)
     * @return Coordinata matematica corrispondente
     */
    QPointF pixelToMath(const QPointF &pos);
    /**
     * @brief Disegna tutte le linee confermate col rispettvo colore
     * e l'anteprima tratteggiata dell'operazione di disegno in corso.
     * @param painter Painter già configurato col sistema di coordinate attivo
     */
    void drawUserLines(QPainter &painter);

    // Semplificazione della polilinea grezza (algoritmo di Douglas-Peucker)

    /**
     * @brief         Semplifica una polilinea grezza (i campioni del mouse durante
     *                il disegno a mano libera) tramite l'algoritmo di Douglas-Peucker,
     *                riducendo il numero di segmenti e mantenendo la forma percepita
     *                entro la tolleranza indicata.
     * @param points  Sequenza di punti grezzi da semplificare
     * @param epsilon Distanza massima ammessa tra un punto scartato e la
     *                linea retta che lo approssima
     * @return        Sottoinsieme ordinato di points, sempre includente primo e
     *                ultimo punto
     */
    std::vector<QPointF> simplifyPolyline(const std::vector<QPointF>& points, double epsilon) const;
    /**
     * @brief          Passo ricorsivo dell'algoritmo di Douglas-Peucker: trova il
     *                 punto più distante dalla corda che congiunge points[startIdx] e
     *                 points[endIdx]; se la distanza supera epsilon lo marca come da
     *                 mantenere e ricorre sulle due metà, altrimenti scarta l'intero
     *                 sotto-tratto intermedio.
     * @param points   Sequenza completa di punti grezzi
     * @param startIdx Indice di inizio del sotto-tratto in esame
     * @param endIdx   Indice di fine del sotto-tratto in esame
     * @param epsilon  Soglia di distanza per decidere se mantenere un punto
     * @param keep     [out] Vettore parallelo a points, aggiornato in-place
     *                 marcando a true gli indici dei punti da mantenere
     */
    void simplifyPolylineRecursive(const std::vector<QPointF>& points, int startIdx, int endIdx,
                                   double epsilon, std::vector<bool>& keep) const;

    /**
     * @brief         Inserisce una nuova linea in m_drawnLines, gestendo
     *                automaticamente le intersezioni con le linee esistenti: ogni linea
     *                esistente intersecata (fuori tolleranza epsilon dai propri estremi)
     *                viene spezzata in due, e la nuova linea viene a sua volta spezzata
     *                in corrispondenza degli stessi punti di intersezione, cosicché ogni
     *                incrocio produca un vertice condiviso reale nel grafo risultante.
     * @param newLine Linea da inserire (i suoi estremi vengono letti da
     *                newLine.p1()/p2(), non da variabili membro — la
     *                funzione può quindi essere chiamata più volte in
     *                sequenza per segmenti diversi, come accade per ogni
     *                tratto della curva semplificata in Mode_Curve)
     */
    void saveNewLines(QLineF &newLine);

};

#endif // FACECANVAS2D_H
