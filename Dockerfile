FROM ubuntu:24.04

# Evita domande interattive durante l'installazione dei pacchetti
ENV DEBIAN_FRONTEND=noninteractive

# Directory dedicata alle dipendenze scaricate automaticamente (fuori dal repo)
ENV DEPS_DIR=/opt/deps
ENV EIGEN_DIR=${DEPS_DIR}/eigen-5.0.0
ENV LIBIGL_DIR=${DEPS_DIR}/libigl
ENV TRIANGLE_DIR=${DEPS_DIR}/triangle-master

# Eigen e libigl sono a sola intestazione: il compilatore le trova qui
# anche se nel .pro i percorsi puntano alla cartella del progetto.
ENV CPLUS_INCLUDE_PATH=${EIGEN_DIR}:${LIBIGL_DIR}/include

# Build: compilatore, Qt 6, OpenGL, CGAL e strumenti per scaricare/preparare librerie
# Qualita': analisi statica/dinamica, copertura, documentazione, utilita'
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential ccache git ca-certificates curl tar \
    qmake6 qt6-base-dev qt6-base-dev-tools libqt6opengl6-dev libgl1-mesa-dev \
    libcgal-dev libgmp-dev libmpfr-dev libboost-all-dev \
    cppcheck clang-tidy valgrind lcov doxygen graphviz \
 && rm -rf /var/lib/apt/lists/*

# Scarica automaticamente Eigen 5.0.0, libigl e Triangle in /opt/deps
# (controllate tag/branch/URL in base alla versione esatta che vi serve)
RUN mkdir -p "${DEPS_DIR}" \
 && curl -fsSL "https://gitlab.com/libeigen/eigen/-/archive/5.0.0/eigen-5.0.0.tar.gz" | tar -xz -C "${DEPS_DIR}"

RUN git clone --depth 1 "https://github.com/libigl/libigl.git" "${LIBIGL_DIR}"

RUN git clone --depth 1 --branch master "https://github.com/libigl/triangle.git" "${TRIANGLE_DIR}"

# Nessuno schermo in CI: Qt usa la piattaforma "offscreen"
ENV QT_QPA_PLATFORM=offscreen

# Cartella di ccache (pronta per essere messa in cache in CI)
ENV CCACHE_DIR=/ccache