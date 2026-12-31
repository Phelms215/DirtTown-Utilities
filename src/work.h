// What the hands do: each thing one carries has its own work, and so have empty hands
#pragma once
#include "goods.h"

namespace work {
void Open();
void Tick();                                                       // empty hands
void Held(goods::Kind k, HandHeld* h);
void LetGo();
void Changed();                                                    // the hands are otherwise now: the press that did it does nothing more
// Holding the work key at something for so long. what: any number that tells one spot from another. True once, when it is done
bool Takes(uint32_t what, double seconds, bool held);
double Share();                                                    // how much of that is done
const char* ClimbWord();                                           // what the other key does at the van's bucket, or null
}
