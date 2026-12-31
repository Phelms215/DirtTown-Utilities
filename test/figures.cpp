// The file tools/models.py wrote, read the way the plugin does, and every figure the plugin asks for
#include "../src/base/figures.h"
#include "../src/base/file.h"
#include "check.h"
int main() {
    std::string text, why;
    base::Figures f;
    Check("figures.toml is there", base::ReadFile("build/dirttown_utilities/utilities_models/figures.toml", &text));
    Check("reads", base::ReadFigures(text, &f, &why));
    if (!why.empty()) printf("%s\n", why.c_str());
    for (const char* n : { "bucket_floor", "bucket_levers" }) Check(n, f.At("service_van", n).body == "basket");
    Check("bucket_inside", f.points.count("service_van.bucket_inside") == 1);
    Check("low_max", f.Number("service_van.guard", "low_max", 0) > 0 && f.Number("service_van.guard", "lead_max", 0) > 0 && f.Number("service_van.guard", "lead_min_beside", 0) < 0);
    const auto list = [&](const char* n, size_t k) { Check(n, f.lists[std::string("service_van.guard.") + n].size() == k); };
    list("beside", 2); list("arms", 2); list("rise_min", 3);       // test/boom.cpp drives the boom with them
    return Done();
}
