#include "Layout.hpp"
#include <cstdlib>
#include <iostream>
using namespace stageslice;
static void check(bool result, int line) {
    if (!result) { std::cerr << "Failed on line " << line << "\n"; std::exit(1); }
}
#define CHECK(...) check((__VA_ARGS__),__LINE__)

int main() {
    CHECK(panelDpi(96,1920,1080)==96);
    CHECK(panelDpi(192,3840,2160)==192);
    CHECK(panelDpi(192,1008,640)*panelHeight<=640*96);
    CHECK(panelDpi(144,600,1200)*panelWidth<=600*96);
    for (int w : {1365,1920,3440,3841,5120}) {
        Rect screen{-w,-80,w,1440};
        for (int n : {2,3}) {
            int last = screen.x;
            for (int i=0;i<n;i++) {
                Region r{n==2 ? Layout::halves : Layout::thirds,i};
                auto part = r.crop(screen);
                CHECK(part.x==last && part.y==screen.y && part.h==screen.h);
                CHECK(!part.overlaps(spare(screen,part)));
                last = part.right();
            }
            CHECK(last==screen.right());
        }
        for (int width=10;width<=95;width++) {
            for (int offset=0;offset<=100-width;offset++) {
                auto part = Region{Layout::custom,0,width,offset}.crop(screen);
                CHECK(part.x>=screen.x && part.right()<=screen.right());
                CHECK(!part.overlaps(spare(screen,part)));
            }
        }
    }
    Rect wide{0,0,3440,1440};
    CHECK(Region{Layout::wide,1}.crop(wide)==Rect{440,0,2560,1440});
    CHECK(Region{Layout::halves,1}.crop(wide)==Rect{1720,0,1720,1440});
    Rect screen{-1920,400,1920,1080}, canvas{0,0,960,640};
    CHECK(fit(screen,canvas)==Rect{0,50,960,540});
    CHECK(fit(screen,{})==Rect{});
    std::cout << "All layout tests passed\n";
}
