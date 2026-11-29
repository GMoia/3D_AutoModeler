#include "DataModel.h"
#include <set>

std::vector<double> DataModel::getXFromFront() const {
    std::set<double> vals;
    for (const auto& l : linesFrontXY) { vals.insert(l.p1().x()); vals.insert(l.p2().x()); }
    return std::vector<double>(vals.begin(), vals.end());
}

std::vector<double> DataModel::getYFromFront() const {
    std::set<double> vals;
    for (const auto& l : linesFrontXY) { vals.insert(l.p1().y()); vals.insert(l.p2().y()); }
    return std::vector<double>(vals.begin(), vals.end());
}

std::vector<double> DataModel::getYFromLateral() const {
    std::set<double> vals;
    for (const auto& l : linesLateralYZ) { vals.insert(l.p1().y()); vals.insert(l.p2().y()); }
    return std::vector<double>(vals.begin(), vals.end());
}

std::vector<double> DataModel::getZFromLateral() const {
    std::set<double> vals;
    for (const auto& l : linesLateralYZ) { vals.insert(l.p1().x()); vals.insert(l.p2().x()); }
    return std::vector<double>(vals.begin(), vals.end());
}

std::vector<double> DataModel::getXFromTop() const {
    std::set<double> vals;
    for (const auto& l : linesTopZX) { vals.insert(l.p1().y()); vals.insert(l.p2().y()); } // Y è sulle X
    return std::vector<double>(vals.begin(), vals.end());
}

std::vector<double> DataModel::getZFromTop() const {
    std::set<double> vals;
    for (const auto& l : linesTopZX) { vals.insert(l.p1().x()); vals.insert(l.p2().x()); } // Z è sulle X
    return std::vector<double>(vals.begin(), vals.end());
}
