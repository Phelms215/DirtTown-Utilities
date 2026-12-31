// Points and measures of the items and models: utilities_models/figures.toml, which tools/models.py writes
#pragma once
#include <map>
#include <string>
#include <vector>

namespace base {
struct Point { std::string body; double at[3] = {}; bool there = false; };
struct Figures {
    std::map<std::string, Point> points;                           // "pole.butt"
    std::map<std::string, double> numbers;
    std::map<std::string, std::vector<Point>> rows;                // lists of points
    std::map<std::string, std::vector<double>> lists;              // and of plain numbers
    const Point& At(const std::string& what, const std::string& name) const;      // there: false when it has none
    double Number(const std::string& what, const std::string& name, double otherwise) const;
};
bool ReadFigures(const std::string& text, Figures* out, std::string* why);
}
