#ifndef MYOPENGLVIEW_H
#define MYOPENGLVIEW_H

#include "camera.h"
#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <Eigen/Dense>

class QKeyEvent;
class QMouseEvent;

/**
 * @brief Widget OpenGL per il rendering nativo del solido 3D ricostruito.
 */
class MyOpenGLView : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    /**
     * @brief Costruisce il widget abilitando il focus da tastiera forte,
     * necessario per intercettare i tasti di movimento della camera.
     */
    explicit MyOpenGLView(QWidget *parent = nullptr);

    /**
     * @brief Carica un solido (V,F) nel buffer GPU e adatta la camera
     * al suo bounding box.
     *
     * Costruisce un buffer NON indicizzato (flat shading): ogni triangolo
     * riceve 3 vertici propri con la normale della propria faccia,
     * duplicando i vertici condivisi.
     *
     * @param V  #V x 3, vertici del solido (es. Extruder::Mesh3D::V)
     * @param F  #F x 3, triangoli (es. Extruder::Mesh3D::F)
     */
    void setMesh(const Eigen::MatrixXd& V, const Eigen::MatrixXi& F);

protected:

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

    /**
     * @brief Inizializza il contesto OpenGL: colore di sfondo, culling
     * delle facce posteriori (coerente col winding CCW garantito da
     * Extruder/MeshBoolean), depth test, caricamento shader, creazione
     * di VAO/VBO (inizialmente vuoto) e camera di default.
     */
    void initializeGL() override;

    /**
     * @brief Compila e collega vertex e fragment shader (13.vert/13.frag,
     * illuminazione Ambient + Diffuse con luce direzionale) nel program
     * OpenGL usato da paintGL().
     */
    void load_shader_program();

    /**
     * @brief Disegna il frame corrente: applica le matrici di trasformazione
     * e gli uniform di illuminazione, poi disegna la mesh caricata (se
     * presente) con glDrawArrays in modalità non indicizzata.
     */
    void paintGL() override;

    /**
     * @brief Aggiorna il viewport OpenGL e la matrice di proiezione
     * prospettica in base alle nuove dimensioni del widget.
     * @param w Nuova larghezza, in pixel
     * @param h Nuova altezza, in pixel
     */
    void resizeGL(int w, int h) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    GLuint vao, vbo, shaderProgram; ///< Handle OpenGL: Vertex Array Object,
                                    ///< Vertex Buffer Object e programma shader attivo
    Camera camera;                  ///< Camera virtuale, orientata automaticamente da fitCameraToBounds()

    GLsizei m_vertexCount = 0;      ///< Contatore dei vertici da disegnare

    // Piani di clipping: valori di default finché nessuna mesh è caricata,
    // poi adattati alla scala reale dell'oggetto da fitCameraToBounds().
    float m_nearPlane = 0.1f;
    float m_farPlane  = 100.0f;

    bool m_isRotating = false; ///< true mentre si trascina per ruotare la vista

    /**
     * @brief Posiziona automaticamente la camera in base al bounding box
     * del solido caricato, così che l'intero oggetto risulti visibile e
     * ben inquadrato indipendentemente dalla sua scala assoluta.
     *
     * Calcola centro e raggio (metà diagonale) del bounding box, posiziona
     * la camera a distanza proporzionale al raggio lungo una direzione
     * fissa non allineata agli assi (vista a tre quarti), e adatta i piani
     * di clipping near/far proporzionalmente alla stessa scala.
     *
     * @param V #V x 3, vertici del solido di cui calcolare il bounding box
     */
    void fitCameraToBounds(const Eigen::MatrixXd& V);
};
#endif // MYOPENGLVIEW_H
