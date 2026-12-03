#pragma once
#include <QMainWindow>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QTimer>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <list>
#include <QHBoxLayout>
#include <QLabel>
#include <QSlider>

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

    void togglePause();
    void resetSimulation();
    void zoomIn();
    void zoomOut();
    void setTimeScale(int value);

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

    // real-world constants
    // units: km and km/s
    constexpr static double SUN_MU = 1.327e11;
    constexpr static double EARTH_R = 149.6e6;
    constexpr static double MARS_R = 227.9e6;
    constexpr static double VISUAL_SCALE = 1.0e-6; // 1 pixel = 1 million km

    // Mars
    double marsAngle;
    double marsAngularVelocity;
    QGraphicsEllipseItem* marsVisual;

    // Earth
    double earthAngle;
    double earthAngularVelocity;
    QGraphicsEllipseItem* earthVisual;

    // launch window tracking
    bool waitingForLaunchWindow = false;
    double targetPhaseAngle = 0.0;
    double pendingDepartureBurn = 0.0;

    QLabel* statsLabel;
    QLabel* timeLabel;
    QPushButton* pauseButton;
    QPushButton* resetButton;
    int timeWarpSteps = 1000;
    bool isPaused = false;

    double totalSimTime = 0.0;
    double timeSinceLaunch = 0.0;
};