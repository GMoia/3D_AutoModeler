QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += opengl widgets openglwidgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    DataModel.cpp \
    Extruder.cpp \
    FaceCanvas2D.cpp \
    GeometryUtils.cpp \
    MeshBoolean.cpp \
    MeshIO.cpp \
    PolygonBuilder.cpp \
    graphics/utilities.cpp \
    graphics/transform.cpp \
    graphics/camera.cpp \
    MyOpenGLView.cpp \
    main.cpp \
    mainwindow.cpp \
    triangle-master/triangle.cpp


HEADERS += \
    DataModel.h \
    Extruder.h \
    FaceCanvas2D.h \
    GeometryUtils.h \
    MeshBoolean.h \
    MeshIO.h \
    PolygonBuilder.h \
    graphics/utilities.h \
    graphics/transform.h \
    graphics/camera.h \
    MyOpenGLView.h \
    mainwindow.h \
    triangle-master/triangle.h


FORMS += \
    mainwindow.ui

INCLUDEPATH += $$PWD/graphics $$PWD/eigen-5.0.0 $$PWD/libigl/include $$PWD/triangle-master $$PWD/gmp_mpfr/include

INCLUDEPATH += $$PWD/Boost_Lib $$PWD/CGAL-6.2/include

LIBS += -L$$PWD/gmp_mpfr/lib -lgmp -lmpfr

DEFINES += TRILIBRARY ANSI_DECLARATORS CGAL_HEADER_ONLY CGAL_USE_GMP CGAL_USE_MPFR

QMAKE_CXXFLAGS += -Wno-narrowing -frounding-math -Wno-sign-compare
QMAKE_CXXFLAGS += -O1

win32 {
    # Solo MinGW/Windows: il formato COFF ha un limite sul numero di sezioni
    # per file oggetto, superato dai template di CGAL.
    QMAKE_CXXFLAGS += -Wa,-mbig-obj

    QMAKE_POST_LINK += $$QMAKE_COPY $$shell_path($$PWD/gmp_mpfr/bin/libgmp-10.dll) $$shell_path($$OUT_PWD/debug/) $$escape_expand(\\n\\t)
    QMAKE_POST_LINK += $$QMAKE_COPY $$shell_path($$PWD/gmp_mpfr/bin/libmpfr-6.dll) $$shell_path($$OUT_PWD/debug/) $$escape_expand(\\n\\t)
}

unix:!win32 {
    # Su Linux/WSL copia eventuali librerie condivise (.so) locali se presenti,
    # oppure lascia vuoto se usi le librerie già installate nel sistema.
    exists($$PWD/gmp_mpfr/lib/libgmp.so*): QMAKE_POST_LINK += $$QMAKE_COPY $$shell_path($$PWD/gmp_mpfr/lib/libgmp.so*) $$shell_path($$OUT_PWD/) $$escape_expand(\\n\\t)
    exists($$PWD/gmp_mpfr/lib/libmpfr.so*): QMAKE_POST_LINK += $$QMAKE_COPY $$shell_path($$PWD/gmp_mpfr/lib/libmpfr.so*) $$shell_path($$OUT_PWD/) $$escape_expand(\\n\\t)
}

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
