// While one of our screens is open, some keys are for it and the game's window does not get to see them: Escape, or the game's menu would open on top,
// and while building in 3D the numbers, or the game's own tools would come to hand
#pragma once
namespace escape {
void Hold(bool on, bool numbers = false);
bool Pressed();                                                    // since the last time this was asked
int Number();                                                      // the number that was pressed since then, 0 to 9, or -1
}
