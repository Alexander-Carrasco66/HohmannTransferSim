#pragma once
#include <QMainWindow>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QTimer>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <list>

#include "../core/PhysicsEngine.h"
#include "../core/StateVectors.h"
#include "../entities/Spacecraft.h"
#include "../core/OrbitalMath.h"
// class that holds the camera and the visuals
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // This function will trigger 60 times a second
    void updateSimulation();
    void executeBurn(); // for button

private:
    QGraphicsView* view;
    QGraphicsScene* scene;
    QTimer* timer;
    QPushButton* burnButton;

    PhysicsEngine* engine;
    StateVector* shipState;
    Spacecraft* shipVisual;
    std::list<QGraphicsEllipseItem*> trail;

    bool burnExecuted = false;

    double pendingArrivalBurn = 0.0;
    bool isCoasting = false;
};