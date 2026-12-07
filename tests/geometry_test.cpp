#include "window/Geometry.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"failed at line %d: %s\n",__LINE__,#x); return EXIT_FAILURE; } } while (false)
int main() {
    using namespace Geometry;
    QRect area(-1920,40,1920,1040);
    const QSize manual(480,270);
    CHECK(sizeForManualWindow({3840,2160},manual).toSize()==manual);
    CHECK(sizeForManualWindow({90,160},manual).toSize()==QSize(270,480));
    CHECK(sizeForManualWindow({64,64},manual).toSize()==QSize(360,360));
    CHECK(sizeForManualWindow({15000,400},manual).toSize()==QSize(480,13));
    const auto tall=sizeForManualWindow({100,50000},manual);
    CHECK(tall.toSize()==QSize(1,480));
    const QRect smallMonitor(-600,0,600,320);
    CHECK(smallMonitor.contains(place(tall,1,smallMonitor,smallMonitor.center(),1,false)));
    for (auto size : {QSize(1920,1080),QSize(1080,1920),QSize(14,14),QSize(1,50000),QSize(80000,1)})
        for (double dpi : {1.,1.25,1.5,2.}) {
            auto r=place(size,dpi,area,area.center(),.85,false);
            CHECK(area.contains(r)); CHECK(r.width() <= std::max(1,qRound(size.width()/dpi)));
            CHECK((r.center()-area.center()).manhattanLength()<=2);
            CHECK(r.width()<=qRound(area.width()*.85)); CHECK(r.height()<=qRound(area.height()*.85));
        }
    QRect initial(-600,100,320,180);
    for (int edge : {1,2,4,8,5,6,9,10}) {
        QRect r=resize({-700,150,470,207},initial,edge,16./9.,area.size(),24);
        CHECK(std::abs(r.width()*9.-r.height()*16.)<=13);
        if (edge & Left) CHECK(r.right()==initial.right());
        if (edge & Right) CHECK(r.left()==initial.left());
        if (edge & Top) CHECK(r.bottom()==initial.bottom());
        if (edge & Bottom) CHECK(r.top()==initial.top());
        if (!(edge & (Top|Bottom))) CHECK(std::abs(r.center().y()-initial.center().y())<=1);
        if (!(edge & (Left|Right))) CHECK(std::abs(r.center().x()-initial.center().x())<=1);
    }
    for (int band : {7,9,11,14}) {
        const QSize s(300,200);
        CHECK(hit({0,0},s,band)==5); CHECK(hit({299,0},s,band)==6);
        CHECK(hit({0,199},s,band)==9); CHECK(hit({299,199},s,band)==10);
        CHECK(hit({2,100},s,band)==1); CHECK(hit({298,100},s,band)==2);
        CHECK(hit({150,1},s,band)==4); CHECK(hit({150,198},s,band)==8);
        CHECK(hit({band,band},s,band)==0);
    }
}
