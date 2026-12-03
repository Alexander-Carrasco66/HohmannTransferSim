#include "MainWindow.h"
// implementation
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Hohmann Transfer Simulation");
    resize(1100, 800);

    QWidget* centralWidget = new QWidget(this);
    QHBoxLayout* mainLayout = new QHBoxLayout(centralWidget);

    // simulation canvas
    scene = new QGraphicsScene(this);
    scene->setSceneRect(-2000, -2000, 4000, 4000);
    view = new QGraphicsView(scene, this);
    view->setRenderHint(QPainter::Antialiasing);

    // settings canvas
    QWidget* controlPanel = new QWidget();
    controlPanel->setFixedWidth(220);

    QVBoxLayout* controlLayout = new QVBoxLayout(controlPanel);

    statsLabel = new QLabel("", this);
    statsLabel->setAlignment(Qt::AlignTop);
    timeLabel = new QLabel("", this);
    // timeLabel->setAlignment(Qt::AlignBottom);

    burnButton = new QPushButton("Start", this);
    burnButton->setFixedHeight(40);

    pauseButton = new QPushButton("Pause", this);
    resetButton = new QPushButton("Reset Simulation", this);

    QPushButton* zoomInBtn = new QPushButton("Zoom in", this);
    QPushButton* zoomOutBtn = new QPushButton("Zoom out", this);

    QLabel* speedLabel = new QLabel("Time Scale:", this);
    QSlider* speedSlider = new QSlider(Qt::Horizontal, this);
    speedSlider->setRange(10, 5000);
    speedSlider->setValue(1000);

    // add widgets to the right-side panel
    controlLayout->addWidget(burnButton);
    controlLayout->addWidget(pauseButton);
    controlLayout->addWidget(resetButton);
    controlLayout->addWidget(zoomInBtn);
    controlLayout->addWidget(zoomOutBtn);
    controlLayout->addWidget(speedLabel);
    controlLayout->addWidget(speedSlider);
    controlLayout->addWidget(timeLabel);
    controlLayout->addWidget(statsLabel, 1);

    mainLayout->addWidget(view, 1);
    mainLayout->addWidget(controlPanel);
    setCentralWidget(centralWidget);

    connect(pauseButton, &QPushButton::clicked, this, &MainWindow::togglePause);
    connect(resetButton, &QPushButton::clicked, this, &MainWindow::resetSimulation);
    connect(zoomInBtn, &QPushButton::clicked, this, &MainWindow::zoomIn);
    connect(zoomOutBtn, &QPushButton::clicked, this, &MainWindow::zoomOut);
    connect(speedSlider, &QSlider::valueChanged, this, &MainWindow::setTimeScale);
    
    
    // physics and graphics setup
    engine = new PhysicsEngine(SUN_MU);

    // draw the Sun at (0,0)
    scene->addEllipse(-15, -15, 30, 30, QPen(Qt::NoPen), QBrush(Qt::yellow));
    
    // draw Mars's orbit
    double marsVisualR = MARS_R * VISUAL_SCALE;
    scene->addEllipse(-marsVisualR, -marsVisualR, marsVisualR*2, marsVisualR*2, QPen(Qt::green, 1, Qt::DashLine), QBrush(Qt::NoBrush));

    // spawn Mars
    marsAngle = 1.0; // start at an offset
    marsAngularVelocity = std::sqrt(SUN_MU / std::pow(MARS_R, 3));
    marsVisual = scene->addEllipse(-5, -5, 10, 10, QPen(Qt::NoPen), QBrush(QColor(255, 100, 0)));

    // spawn Earth
    earthAngle = 0.0;
    earthAngularVelocity = std::sqrt(SUN_MU / std::pow(EARTH_R, 3));
    earthVisual = scene->addEllipse(-6, -6, 12, 12, QPen(Qt::NoPen), QBrush(Qt::blue));
    
    // draw Earth's orbit
    double earthVisualR = EARTH_R * VISUAL_SCALE;
    scene->addEllipse(-earthVisualR, -earthVisualR, earthVisualR*2, earthVisualR*2, QPen(Qt::white, 1, Qt::DashLine), QBrush(Qt::NoBrush));

    // spawn spacecraft at Earth
    double earthVelocity = std::sqrt(SUN_MU / EARTH_R);
    shipState = new StateVector{EARTH_R, 0.0, 0.0, earthVelocity};

    engine->addEntity(shipState);
    shipVisual = new Spacecraft(shipState, 4.0, Qt::red);
    scene->addItem(shipVisual->getGraphicsItem());

    // hide spacecraft initially
    shipVisual->getGraphicsItem()->setVisible(false);

    // wiring signals
    connect(burnButton, &QPushButton::clicked, this, &MainWindow::executeBurn);

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::updateSimulation);
    timer->start(16);
}

MainWindow::~MainWindow() {
    delete engine;
    delete shipState;
    delete shipVisual;
}

void MainWindow::updateSimulation(){
    // 100 seconds per tick * 1000 ticks = 100,000 simulated seconds per visual frame
    double PHYSICS_DT = 100.0;
    // run the math backend thousands of times
    for (int i = 0; i < timeWarpSteps; ++i){
        engine->step(PHYSICS_DT);

        totalSimTime += PHYSICS_DT;

        if (isCoasting) {
            timeSinceLaunch += PHYSICS_DT;
        }

        // advance Mars's angle
        marsAngle += marsAngularVelocity * PHYSICS_DT;

        // keep angle in bounds
        if (marsAngle > 2.0 * 3.1415926535) {
            marsAngle -= 2.0 * 3.1415926535;
        }

        // advance Earth's angle
        earthAngle += earthAngularVelocity * PHYSICS_DT;
        if (earthAngle > 2.0 * 3.1415926535){
            earthAngle -= 2.0 * 3.1415926535;
        }

        // 1st burn
        if (waitingForLaunchWindow) {
            double shipAngle = std::atan2(shipState->y, shipState->x);
            double relativeAngle = marsAngle - shipAngle;

            // normalize angle
            while (relativeAngle < 0.0){
                relativeAngle += 2.0 * 3.1415926535;
            }
            while (relativeAngle >= 2.0 * 3.1415926535){
                relativeAngle -= 2.0 * 3.1415926535;
            }

            // if planets align within a 0.005 radian tolerance, burn
            if (std::abs(relativeAngle - targetPhaseAngle) < 0.005){
                double current_speed = std::sqrt(shipState->vx * shipState->vx + shipState->vy * shipState->vy);

                shipState->vx += pendingDepartureBurn * (shipState->vx / current_speed);
                shipState->vy += pendingDepartureBurn * (shipState->vy / current_speed);

                waitingForLaunchWindow = false;
                isCoasting = true;

                shipVisual->getGraphicsItem()->setVisible(true);

                burnButton->setText("Burn Complete");
            }
        }

        // 2nd burn
        if (isCoasting) {
            // calculate the dot product of position and velocity
            double dotProduct = (shipState->x * shipState->vx) + (shipState->y * shipState->vy);

            // calculate current distance from center
            double r = std::sqrt(shipState->x * shipState->x + shipState->y * shipState->y);

            if (dotProduct <= 0.0 && r > (EARTH_R + 10000.0)) {
                // calculate current speed
                double current_speed = std::sqrt(shipState->vx * shipState->vx + shipState->vy * shipState->vy);

                // apply the saved arrival burn prograde
                shipState->vx += pendingArrivalBurn * (shipState->vx / current_speed);
                shipState->vy += pendingArrivalBurn * (shipState->vy / current_speed);

                // disarm trigger and update ui
                isCoasting = false;
                burnButton ->setText("Transfer Complete");
            }
        }
    }

    // update UI once per frame after the math finishes
    shipVisual->updateVisualPosition(VISUAL_SCALE);

    // update Mars visuals
    double marsPhysicsX = MARS_R * std::cos(marsAngle);
    double marsPhysicsY = MARS_R * std::sin(marsAngle);
    marsVisual->setPos(marsPhysicsX * VISUAL_SCALE, -marsPhysicsY * VISUAL_SCALE);

    // update Earth visuals
    double earthPhysicsX = EARTH_R * std::cos(earthAngle);
    double earthPhysicsY = EARTH_R * std::sin(earthAngle);
    earthVisual->setPos(earthPhysicsX * VISUAL_SCALE, -earthPhysicsY * VISUAL_SCALE);

    // Visual trail
    
    // Spawn a new trail particle at the current spacecraft position.
    // We draw a tiny 2x2 dot and offset it by -1 to perfectly center it.
    if (shipVisual->getGraphicsItem()->isVisible()) {
        double screenX = shipState->x * VISUAL_SCALE; 
        double screenY = -shipState->y * VISUAL_SCALE;
        
        QGraphicsEllipseItem* dot = scene->addEllipse(screenX - 1, screenY - 1, 2, 2, QPen(Qt::NoPen), QBrush(Qt::gray));
        dot->setOpacity(0.8); // Start slightly transparent
        
        // Add the new dot to our tracker list
        trail.push_back(dot);
    }


    // 2. Loop through all existing dots to fade and clean them up
    for (auto it = trail.begin(); it != trail.end(); ) {
        QGraphicsEllipseItem* particle = *it;
        
        // Reduce opacity by 0.01 per frame (fades out over ~1.3 seconds)
        particle->setOpacity(particle->opacity() - 0.01);
        
        // If the particle is invisible, remove it from the screen and memory
        if (particle->opacity() <= 0.0) {
            scene->removeItem(particle);
            delete particle;             // Free the RAM
            it = trail.erase(it);        // Safely remove from the C++ list
        } else {
            ++it; // Move to the next particle
        }
    }

    // stats
    double current_speed = std::sqrt(shipState->vx * shipState->vx + shipState->vy * shipState->vy);
    
    double dx = shipState->x - marsPhysicsX;
    double dy = shipState->y - marsPhysicsY;
    double dist_to_mars = std::sqrt(dx * dx + dy * dy);

    double totalDays = totalSimTime / 86400.0;
    double launchDays = timeSinceLaunch / 86400.0;

    double framesPerSecond = 1000.0 / 16.0;
    double trueMultiplier = (timeWarpSteps * PHYSICS_DT) * framesPerSecond;

    QString timeText = QString("%6M x Real Time\n\n").arg(trueMultiplier / 1000000.0, 0, 'f', 2);
    QString statsText = QString(
        "Elapsed Time:\n%1 Days\n\n"
        "Transit Time:\n%2 Days\n\n"
        "Spacecraft Speed:\n%3 km/s\n\n"
        "Distance to Mars:\n%4 million km\n\n"
    ).arg(totalDays, 0, 'f', 1).arg(launchDays, 0, 'f', 1).arg(current_speed, 0, 'f', 2).arg(dist_to_mars / 1e6, 0, 'f', 2);

    statsLabel->setText(statsText);
    timeLabel->setText(timeText);
}

void MainWindow::executeBurn() {
    if (burnExecuted) return;

    // calculate math
    HohmannManeuver maneuver = calculate_hohmann(EARTH_R, MARS_R, SUN_MU);

    // save the burns required
    pendingDepartureBurn = maneuver.departure_burn;
    pendingArrivalBurn = maneuver.arrival_burn;

    // calculate and save required phase angle
    targetPhaseAngle = calculate_phase_angle(MARS_R, SUN_MU, maneuver.time_of_flight);

    // 4. Arm the trigger
    waitingForLaunchWindow = true;
    burnExecuted = true;

    // arm trigger
    burnButton->setText("Waiting for Alignment...");
    burnButton->setEnabled(false);
}

void MainWindow::togglePause() {
    isPaused = !isPaused;
    if (isPaused) {
        timer->stop();
        pauseButton->setText("Resume");
    }
    else {
        timer->start(16);
        pauseButton->setText("Pause");
    }
}

void MainWindow::setTimeScale(int value){
    timeWarpSteps = value;
}

void MainWindow::zoomIn(){
    view->scale(1.2, 1.2);
}

void MainWindow::zoomOut(){
    view->scale(1.0 / 1.2, 1.0 / 1.2);
}

void MainWindow::resetSimulation(){
    // reset everything
    waitingForLaunchWindow = false;
    isCoasting = false;
    burnExecuted = false;
    
    earthAngle = 0.0;
    marsAngle = 1.0;

    totalSimTime = 0.0;
    timeSinceLaunch = 0.0;

    double earthVelocity = std::sqrt(SUN_MU / EARTH_R);
    shipState->x = EARTH_R;
    shipState->y = 0.0;
    shipState->vx = 0.0;
    shipState->vy = earthVelocity;
    shipVisual->getGraphicsItem()->setVisible(false);

    for (QGraphicsEllipseItem* particle : trail) {
        scene->removeItem(particle);
        delete particle;
    }
    trail.clear();
    
    burnButton->setText("Start");
    burnButton->setEnabled(true);
}