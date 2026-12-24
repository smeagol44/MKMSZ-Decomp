#include "draw.h"
#include <cmath>
#include <initializer_list>

namespace {
float wave(double x) { return static_cast<float>(std::sin(x)); }
float sample(unsigned k)
{
    k = k * 747796405u + 2891336453u;
    k = ((k >> ((k >> 28) + 4)) ^ k) * 277803737u;
    return ((k >> 22) ^ k) % 65536 / 65536.f;
}

void ridge(Canvas &c, float x, float y, float w, Color shade, Color light, Color snow)
{
    c.triangle({x-w,456}, {x,y}, {x+w,456}, shade);
    c.triangle({x,y}, {x+w,456}, {x-w*.05f,456}, light);
    float h = 456-y;
    c.triangle({x,y}, {x+w*.48f,y+h*.48f}, {x+w*.16f,y+h*.27f}, snow);
    c.triangle({x,y}, {x-w*.32f,y+h*.32f}, {x-w*.10f,y+h*.18f}, snow);
    c.triangle({x,y}, {x-w*.04f,y+h*.37f}, {x+w*.13f,y+h*.21f}, snow);
}

void beacon(Canvas &c, const View &v)
{
    float x = 640 + 1.75f * float(v.x);
    float y = 340 + 1.75f * float(v.y) + 5 * wave(v.time * 2);
    bool pulse = v.held & PULSE;
    Color edge = v.flashes % 2 ? 0xffbb64ff : 0x77fff2ff;
    for (int i = 8; i > 0; --i)
        c.disc({x,y}, 13.f + 4*i, (edge & 0xffffff00u) | 10);
    for (float side : {-1.f, 1.f}) {
        c.triangle({x,y+10}, {x+side*34,y-12}, {x+side*14,y+7}, 0x246177ff);
        c.triangle({x,y}, {x+side*34,y-12}, {x+side*20,y+1}, 0xd8fcffff);
        c.line({x+side*20,y+1},{x+side*34,y-12}, edge, 2);
    }
    c.triangle({x,y-16}, {x-13,y+1}, {x+13,y+1}, 0xf9feffff);
    c.triangle({x,y+17}, {x-13,y+1}, {x+13,y+1}, 0x8ac8ddff);
    c.disc({x,y}, 8, 0x07152aff);
    c.disc({x,y}, pulse ? 7 : 4, edge);
    if (pulse) c.disc({x,y}, 26, 0xffffffff); // Measurable discrete flash.
    if (v.cut) for (int i=0; i<12; ++i) {
        float a = wave(i*.523599), b = wave(i*.523599 + 1.5708);
        c.line({x+36*a,y+36*b},{x+48*a,y+48*b},edge,3);
    }
}
}

void draw_night_signal(Canvas &c, const View &v)
{
    c.wash({-700,-450},{1980,460},0x060c21ff,0x234b77ff);
    c.wash({-700,220},{1980,460},0x71538600,0xd77f8bff);
    for (int i=0; i<180; ++i) {
        float x = sample(i) * 1680 - 200, y = sample(i+201) * 460 - 90;
        c.disc({x,y}, 0.6f + sample(i+401), 0xceeaff88);
        if (i % 15 == 0) c.line({x,y-3},{x,y+3},0xfaffffc0);
    }
    for (int k=0; k<2; ++k) {
        for (int i=-100; i<420; ++i) {
            float x = i*4.f;
            float y = 125 + k*45 + 64*wave(.006*x+v.time*.3+k) + 27*wave(.013*x+.4*v.time);
            float h = 125 + 40*wave(.009*x+k) + 32*sample(i+101);
            Color green = k ? 0x42ffd234 : 0x40baf648;
            c.wash({x,y-h},{x+4,y},green & 0xffffff00u,green);
            c.line({x,y},{x+4,y},k ? 0x81ffdf4a : 0x64faff34,2);
        }
    }
    for (int i=10; i>0; --i) c.disc({905,253}, 56.f+8*i,0xffbb8509);
    c.disc({905,253}, 56, 0xffd7adff);
    ridge(c,1070,208,318,0x494976ff,0x373e6dff,0xef9d9aff);
    ridge(c,760,300,320,0x363d6aff,0x514473ff,0xffbe9aff);
    ridge(c,415,255,325,0x303763ff,0x594876ff,0xf5afa1ff);
    ridge(c,200,196,342,0x192d53ff,0x354571ff,0xb7c0d6ff);
    ridge(c,1140,266,300,0x26305aff,0x172d50ff,0xd1bccdff);
    ridge(c,590,354,267,0x1a2f52ff,0x26395bff,0x7995b2ff);
    c.wash({-700,455},{1980,960},0x364a74ff,0x040e23ff);
    c.wash({-700,456},{1980,570},0xf98ca943,0xfb91ba00);
    for (int i=0; i<350; ++i) {
        float x = 1700 * sample(i+387) - 200 + 15*wave(i+v.time);
        float y = 456 + sample(i+937)*350;
        c.line({x,y},{x+5+sample(i)*58,y},0x94e6fd32,1.5f);
    }
    for (int i=0; i<58; ++i) {
        float x = 905 + wave(17*i+v.time*1.4)*(i+3);
        float y = 458 + 2.15f*i;
        c.line({x-14,y},{x+sample(i)*27,y},0xffc3a862,2);
    }
    for (int side=0; side<2; ++side) {
        for (int i=-100; i<100; ++i) {
            float x = side ? 1280-5.f*i : 5.f*i;
            float base = 545 - i*.9f;
            float h = (110-i)*(.4f+sample(i+200+side*121));
            c.triangle({x-.12f*h,base+4},{x+.12f*h,base+4},{x,base-h},0x0c213cff);
            c.triangle({x-.09f*h,base-.32f*h},{x+.09f*h,base-.32f*h},{x,base-h},0x0c213cff);
            c.line({x,base},{x,base+.22f*h},0x07162b4c,4);
        }
    }
    for (int i=0; i<46; ++i) {
        float x = 640 + 930*wave(.039*v.time + i*23);
        float y = 475 + 205*wave(.11*v.time + i*11);
        c.disc({x,y}, 3.6f, 0x77ffe416);
        c.disc({x,y}, 1.5f, 0x9affe8ac);
    }
    beacon(c, v);
}
