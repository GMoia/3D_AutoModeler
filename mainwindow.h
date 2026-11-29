#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "DataModel.h"
#include <QMainWindow>
#include <QKeyEvent>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void on_actionFull_screen_triggered();

    void on_actionDraw_triggered();

    void on_actionSelect_triggered();

    void on_actionSave_Object_triggered();

    void on_actionZoom_plus_triggered();

    void on_actionZoom_minus_triggered();

    void on_actionZoom_Reset_triggered();

    void updateAllViews();

    void on_actionLoad_Background_triggered();

    void on_actionDelete_triggered();

    void on_actionClear_background_image_triggered();

    void on_actionDraw_Curve_triggered();

private:

    void toggleViewFullScreen();

    void deleteAllImages();

    void deleteAllLines();

    Ui::MainWindow *ui;

    DataModel m_model;

    bool m_isViewFullScreen = false;
    int m_glOriginalRow = 0, m_glOriginalCol = 0;
    int m_glOriginalRowSpan = 1, m_glOriginalColSpan = 1;
};
#endif // MAINWINDOW_H
