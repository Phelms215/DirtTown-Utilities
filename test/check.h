#pragma once
#include <cstdio>
inline int bad = 0, all_checks = 0;
inline void Check(const char* what, bool ok) { all_checks++; if (!ok) { bad++; printf("FAIL %s\n", what); } }
inline int Done() { printf("%d of %d ok\n", all_checks - bad, all_checks); return bad != 0; }
