#include "MyOpenGLView.h"
#include "graphics/utilities.h"
#include "graphics/transform.h"
#include "graphics/camera.h"
#include <QKeyEvent>
#include <QMouseEvent>
#include <vector>

struct Vertex {
    glm::vec3 position; ///< Coordinate spaziali
    glm::vec3 color;    ///< Colore
    glm::vec3 normal; ///< Normale

    Vertex(const glm::vec3 &xyz, const glm::vec3 &rgb, const glm::vec3 &n)
        : position(xyz), color(rgb), normal(n) {}
};

MyOpenGLView::MyOpenGLView(QWidget *parent) : QOpenGLWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
}

void MyOpenGLView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_isRotating = true;
        // Risincronizza il riferimento del mouse ad OGNI nuovo click.
        camera.set_mouse_init_position(static_cast<int>(event->position().x()),
                                       static_cast<int>(event->position().y()));
    } else {
        QOpenGLWidget::mousePressEvent(event);
    }
}

void MyOpenGLView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isRotating) {
        const bool handled = camera.onMouse(static_cast<int>(event->position().x()),
                                            static_cast<int>(event->position().y()));
        if (handled) update();
    } else {
        QOpenGLWidget::mouseMoveEvent(event);
    }
}

void MyOpenGLView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_isRotating = false;
    } else {
        QOpenGLWidget::mouseReleaseEvent(event);
    }
}

void MyOpenGLView::load_shader_program() {

    Shaders s;

    s.push_back(LoadShader(GL_VERTEX_SHADER,"graphics/13.vert"));
    s.push_back(LoadShader(GL_FRAGMENT_SHADER,"graphics/13.frag"));

    shaderProgram = CreateProgram(s);
}

void MyOpenGLView::initializeGL() {
    initializeOpenGLFunctions();

    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);

    glEnable(GL_CULL_FACE);

    glCullFace(GL_BACK);

    glFrontFace(GL_CCW);

    glEnable(GL_DEPTH_TEST);

    // 1. Carica gli shader
    load_shader_program();

    // 2. Setup VAO e VBO
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_STATIC_DRAW); // Buffer vuoto all'avvio

    // Attributo posizione (0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<GLvoid*>(offsetof(struct Vertex, position)));
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<GLvoid*>(offsetof(struct Vertex, color)));
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<GLvoid*>(offsetof(struct Vertex, normal)));
    glEnableVertexAttribArray(2);

    camera.set_camera(
        glm::vec3(0,0,4),
        glm::vec3(0,0,0),
        glm::vec3(0,1,0)
        );
}

void MyOpenGLView::setMesh(const Eigen::MatrixXd& V, const Eigen::MatrixXi& F)
{
    if (V.rows() == 0 || F.rows() == 0) return;

    const glm::vec3 baseColor(0.75f, 0.75f, 0.78f); // grigio

    std::vector<Vertex> vertices;
    vertices.reserve(F.rows() * 3);

    for (int t = 0; t < F.rows(); t++) {
        glm::vec3 p0(V(F(t,0),0), V(F(t,0),1), V(F(t,0),2));
        glm::vec3 p1(V(F(t,1),0), V(F(t,1),1), V(F(t,1),2));
        glm::vec3 p2(V(F(t,2),0), V(F(t,2),1), V(F(t,2),2));

        // Normale di faccia per un triangolo
        glm::vec3 faceNormal = glm::normalize(glm::cross(p1 - p0, p2 - p0));

        vertices.emplace_back(p0, baseColor, faceNormal);
        vertices.emplace_back(p1, baseColor, faceNormal);
        vertices.emplace_back(p2, baseColor, faceNormal);
    }

    // Contesto OpenGL corrente
    makeCurrent();

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
                 vertices.data(), GL_DYNAMIC_DRAW);

    m_vertexCount = static_cast<GLsizei>(vertices.size());

    doneCurrent();

    fitCameraToBounds(V);

    update();
}

void MyOpenGLView::fitCameraToBounds(const Eigen::MatrixXd& V)
{
    const Eigen::Vector3d minP = V.colwise().minCoeff();
    const Eigen::Vector3d maxP = V.colwise().maxCoeff();

    const glm::vec3 center(
        static_cast<float>((minP.x() + maxP.x()) * 0.5),
        static_cast<float>((minP.y() + maxP.y()) * 0.5),
        static_cast<float>((minP.z() + maxP.z()) * 0.5)
        );

    double diag = (maxP - minP).norm();
    float radius = static_cast<float>(diag * 0.5);
    if (radius < 1e-4f) radius = 1.0f; // guardia contro mesh degeneri/puntiformi

    // Vista a tre quarti a distanza proporzionale
    // alla dimensione reale dell'oggetto.
    const glm::vec3 eyeDir = glm::normalize(glm::vec3(1.0f, 0.8f, 1.5f));
    const glm::vec3 eye = center + eyeDir * (radius * 2.5f);

    camera.set_camera(eye, center, glm::vec3(0,1,0));

    m_nearPlane = radius * 0.01f;
    m_farPlane  = radius * 10.0f;

    camera.set_perspective(45.0f,
                           static_cast<float>(width()),
                           static_cast<float>(height()),
                           m_nearPlane, m_farPlane);
}


// Funzione che unisce il sistema di input Qt con la logica della Camera
void MyOpenGLView::keyPressEvent(QKeyEvent *event) {

    // event->key() restituisce l'identificativo numerico del tasto
    bool handled = camera.onSpecialKeyboard(event->key());

    if (handled) {
        update(); // Se la camera si è mossa, ridisegna la schermata (riesegue paintGL)
    } else {
        QOpenGLWidget::keyPressEvent(event); // Altrimenti passa l'evento al widget base
    }
}

void MyOpenGLView::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (m_vertexCount == 0)
        return; // nessuna mesh caricata

    glUseProgram(shaderProgram);

    LocalTransform modelT;

    const glm::mat4 M  = modelT.T();
    const glm::mat4 VP = camera.CP(); // camera+proiezione combinate

    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "Model2World"),
                       1, GL_FALSE, &M[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "World2Camera"),
                       1, GL_FALSE, &VP[0][0]);

    // Illuminazione
    glUniform3f(glGetUniformLocation(shaderProgram, "AmbientLight.color"), 1.0f, 1.0f, 1.0f);
    glUniform1f(glGetUniformLocation(shaderProgram, "AmbientLight.intensity"), 0.2f);

    glUniform3f(glGetUniformLocation(shaderProgram, "DirectionalLight.color"), 1.0f, 1.0f, 1.0f);
    const glm::vec3 lightDir = glm::normalize(glm::vec3(-0.5f, -1.0f, -0.3f));
    glUniform3f(glGetUniformLocation(shaderProgram, "DirectionalLight.direction"),
                lightDir.x, lightDir.y, lightDir.z);

    glUniform1f(glGetUniformLocation(shaderProgram, "DiffusiveLight.intensity"), 0.8f);

    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, m_vertexCount);
    glBindVertexArray(0);
}

void MyOpenGLView::resizeGL(int w, int h){

    if (h == 0) {
        h = 1;
    }

    // Dice a OpenGL come mappare le coordinate sul nuovo spazio pixel del widget
    glViewport(0, 0, w, h);

    // Calcola la prospettiva dinamicamente
    camera.set_perspective(
        45.0f,
        static_cast<float>(w),
        static_cast<float>(h),
        m_nearPlane,
        m_farPlane);

}
