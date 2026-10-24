#pragma once
#include <QGraphicsEllipseItem>
#include <QBrush>
#include "../core/StateVectors.h"
// class that takes the vectors and math and returns the visuals that the Scene will draw
class Spacecraft{
public:
    // Takes the physics state, visual radius, and paint color
    Spacecraft(StateVector* state, double radius, QColor color);

    // Returns the visual item so the Scene can draw it
    QGraphicsEllipseItem* getGraphicsItem() const;

    // Called every frame to map backend (X,Y) to screen (X, Y)
    void updateVisualPosition(double scaleFactor);

private:
    StateVector* physicsState; // the backend math
    QGraphicsEllipseItem* visualItem; // the QT frontend shape
};