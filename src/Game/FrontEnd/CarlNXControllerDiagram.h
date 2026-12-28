// CarlNX (Switch port) v0.9.0: the Controller Setup screen's diagram, the controller in use with what each button does
#ifndef CARLNXCONTROLLERDIAGRAM_H
#define CARLNXCONTROLLERDIAGRAM_H

#ifdef __SWITCH__

// CMenuManager::DrawBackground calls it each frame of SCR_CONTROLLER_CONFIG_PC, between the background and the options.
// The controller, the preset and the player's remapping are read as they are now
void CarlNXDrawControllerDiagram();

// The pictures' texture goes with the menu's own (CMenuManager::UnloadTextures); it may be called at any time, and again
void CarlNXUnloadControllerDiagram();

#endif

#endif
