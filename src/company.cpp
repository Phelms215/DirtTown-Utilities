#include "company.h"
#include "../third_party/economy/economy.h"
namespace company {
static const EconomyApi* economy = nullptr;
void Join() { economy = EconomyBind(); }
bool WindowOpen() { return economy && economy->IsOpen(); }
}
