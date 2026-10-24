#include "Spacecraft.h"
// implementation of Spacecraft
Spacecraft::Spacecraft(StateVector* state, double radius, QColor color){
    physicsState = state;
    visualItem = new QGraphicsEllipseItem();

    // Draw the ellipse
    // Need to offset it because QT draws ellipses starting from the top left
    visualItem->setRect(-radius, -radius, radius * 2, radius * 2);
    visualItem->setBrush(QBrush(color));
}

QGraphicsEllipseItem* Spacecraft::getGraphicsItem() const {
    return visualItem;
}

void Spacecraft::updateVisualPosition(double scaleFactor) {
    // Map the physics coordinates to screen coordinates
    double screenX = physicsState->x * scaleFactor;

    // Invert the Y axis so positive Y goes up
    double screenY = -physicsState->y * scaleFactor;

    // Move the visual item on the canvas
    visualItem->setPos(screenX, screenY);
}