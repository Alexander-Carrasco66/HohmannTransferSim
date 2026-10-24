#include "MainWindow.h"
// implementation
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Hohmann Transfer Simulation");
    resize(800, 850); // window size

    // UI layout setup
    QWidget* centralWidget = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(centralWidget);

    scene = new QGraphicsScene(this);
    // scene->setSceneRect(-400, -400, 800, 800);
    scene->setSceneRect(-2000, -2000, 4000, 4000);
    

    view = new QGraphicsView(scene, this);
    view->setRenderHint(QPainter::Antialiasing);
    view->scale(0.7, 0.7);

    burnButton = new QPushButton("Execute Transfer Burn", this);
    burnButton->setFixedHeight(40);

    layout->addWidget(view);
    layout->addWidget(burnButton);
    setCentralWidget(centralWidget);

    // physics and graphics setup
    engine = new PhysicsEngine(1000.0);

    // earth
    scene->addEllipse(-20, -20, 40, 40, QPen(Qt::NoPen), QBrush(Qt::blue));

    // target orbit(radius = 300)
    // dashed green line to show destination
    scene->addEllipse(-300, -300, 600, 600, QPen(Qt::green, 1, Qt::DashLine), QBrush(Qt::NoBrush));

    // spacecraft
    shipState = new StateVector{150.0, 0.0, 0.0, 2.5819};
    engine->addEntity(shipState);
    shipVisual = new Spacecraft(shipState, 5.0, Qt::red);
    scene->addItem(shipVisual->getGraphicsItem());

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
    // step the physics math forward, dt = 0.16 to keep visual speed manageable
    engine->step(0.16);

    // tell the visual ship to read its new backend (x,y) anmd update the screen
    // scaleFactor = 1.0 because our simplified units fit on screen perfectly
    shipVisual->updateVisualPosition(1.0);

    // autonomous 2nd burn trigger
    if (isCoasting){
        // calculate the dot product of position and velocity
        double dotProduct = (shipState->x * shipState->vx) + (shipState->y * shipState->vy);

        // calculate current distance from center
        double r = std::sqrt(shipState->x * shipState->x + shipState->y * shipState->y);

        // if dot product <= 0, we have reached apoapsis
        // also check r > 200 so burn doesnt trigger at starting periapsis
        if (dotProduct <= 0.0 && r > 200.0) {
            // calculate current speeed
            double current_speed = std::sqrt(shipState->vx * shipState->vx + shipState->vy * shipState->vy);

            // apply the saved arrival burn prograde
            shipState->vx += pendingArrivalBurn * (shipState->vx / current_speed);
            shipState->vy += pendingArrivalBurn * (shipState->vy / current_speed);

            // disarm trigger and update ui
            isCoasting = false;
            burnButton ->setText("Transfer Complete");
        }
    }

    // Visual trail
    
    // Spawn a new trail particle at the current spacecraft position.
    // We draw a tiny 2x2 dot and offset it by -1 to perfectly center it.
    double screenX = shipState->x * 1.0; 
    double screenY = -shipState->y * 1.0;
    
    QGraphicsEllipseItem* dot = scene->addEllipse(screenX - 1, screenY - 1, 2, 2, QPen(Qt::NoPen), QBrush(Qt::gray));
    dot->setOpacity(0.8); // Start slightly transparent
    
    // Add the new dot to our tracker list
    trail.push_back(dot);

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
}

void MainWindow::executeBurn() {
    if (burnExecuted) return;

    // get deltav needed to go from 150 to 300
    HohmannManuever manuever = calculate_hohmann(150.0, 300.0, 1000.0);

    // get spacecrafts current speed
    double current_speed = std::sqrt(shipState->vx * shipState->vx + shipState->vy * shipState->vy);

    // add the deltav to the x and y components of the velocity
    // multiply the scalar burn by the normalized vector to ensure the scalar we trhust strictly forward
    shipState->vx += manuever.departure_burn * (shipState->vx / current_speed);
    shipState->vy += manuever.departure_burn * (shipState->vy / current_speed);

    pendingArrivalBurn = manuever.arrival_burn; // save for later
    isCoasting = true;

    burnExecuted = true;
    burnButton->setText("Coasting... Waiting for Apoapsis");
    burnButton->setEnabled(false); // disable button
}