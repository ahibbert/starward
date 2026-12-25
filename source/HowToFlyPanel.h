/* Starward onboarding reference screen. Released under the GNU GPL v3 or later. */
#pragma once

#include "Panel.h"

class HowToFlyPanel : public Panel {
public:
	explicit HowToFlyPanel(bool pointSteering = false, bool hasPilot = false);
	void Draw() override;

protected:
	bool KeyDown(SDL_Keycode key, Uint16 mod, const Command &command, bool isNewPress) override;
	bool Scroll(double dx, double dy) override;
	bool Drag(double dx, double dy) override;

private:
	double scroll = 0.;
	bool pointSteering = false;
	bool hasPilot = false;
};
