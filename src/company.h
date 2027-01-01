// The player's company, when Economy is installed. Without it everything works and costs nothing. Prices come from dirttown_utilities.prices.toml
#pragma once
namespace company {
void Join();
bool WindowOpen();
void Open();                                                       // another map
void Tick();                                                       // tells what our lines are worth: the land brings that much more
}
