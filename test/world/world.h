// A made-up world the whole mod runs in: ground one can dig, loose pieces, machines, poles, keys and the cards on the screen
#pragma once
#include "../../src/game/game.h"
#include "../../src/game/machine.h"
#include "windows.h"
#include <map>
#include <string>
#include <vector>

namespace world {
constexpr uintptr_t SITE = 77;
struct Machine { std::string item; double at[3] = {}, yaw = 0; float up[3] = { 0, 1, 0 }; bool lies = false; std::map<std::string, double> joints, asks; bool there = true; };      // lies: its +z looks up, as a tower section stands
struct Rock { game::Half half; double at[3] = {}; float yaw = 0; };
struct Pole { uint32_t id; double at[3]; bool live = false, firm = true, there = true; };
extern std::vector<Machine*> machines;
extern std::vector<Rock> rocks;
extern std::vector<Pole> poles;
struct Tied { std::string key; bool source, on, fed; double at[3]; };      // what the mod has brought to Lines & Power; fed: power is on its cable
extern std::map<uint32_t, Tied> tied;
extern int carried;
extern double me[3], yaw, look;                                    // the player, at chest height; yaw 0 looks along z
extern bool work, smooth, frames;                                  // the keys; frames: the screen is drawn too
extern std::map<std::string, bool> keys;                           // of the mod's own settings
extern std::string card, state, does, other, hint, toast;                // what is on the screen now
extern std::vector<std::string> missing;                          // items that begin so are of a pack that is not there today: the game does not know them, and leaves them off the map
extern std::vector<std::string> notes;
extern std::map<std::string, int> drawn;                           // models in the last picture
extern std::string home, save_file;

// what the mod has told Planner, and a plan. A piece's own numbers are its place in the list + 1
extern std::vector<PlanPiece> plan;
extern std::map<std::string, PlanKind> kinds;
extern std::map<std::string, std::string> under;
extern int warned;
// Economy, of this version: an old one until a test sets it to 5. What it was told, and its prices: all it was asked for without one are in there with -1
extern EconomyApi economy;
extern std::vector<double> worths;
extern std::map<std::string, double> prices;
uint32_t Plan(const char* type, double x, double z, uint32_t a = 0, uint32_t b = 0);

void Boot();                                                       // the mod is loaded
void Open(uintptr_t site = SITE);                                  // a map, as if from its save: machines and pieces stay, the mod starts anew
void Run(double seconds);
void Stand(double x, double z, double feet = -1e9);                // on the ground, or that high
void LookAt(double x, double y, double z);
void Hold(double seconds);                                         // the work key
void Dig(double x0, double z0, double x1, double z1, double wide, double deep);      // a trench
void Fill();                                                       // all level again
bool Give(const char* tool);                                       // into the hands
std::string Holding();                                             // the tool, "" for none
Machine* Add(const char* item, double x, double z, double turn = 0);
double Ground(double x, double z);
extern bool water_fits; extern int water_sets, water_reads;       // the game's water: whether the mod may change it, and how often it did, and looked
void Pour(double x0, double z0, double x1, double z1, double level);      // water up to that height
void Settle();                                                     // it evens out, and keeps its volume
double Liters(double x, double z, double within);
float& Water(double x, double z);
void Escape();
void Mouse(float x, float y, int button = -1);                     // moves there; 0 left, 1 right: and clicks
bool Picture(const char* file);                                    // of the screen, as a .ppm
}
