#pragma once
#include "Liike.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace pm
{
// Maiseman koordinaatit ovat samat myös ilman editoria. Ei riippuvuutta ruudun päivitystaajuudesta.
struct ElavaMeri
{
    static constexpr double pintaY = 428 * .70;
    struct Keho
    {
        double x = 0, y = 0, r = 0, massa = 1, dx = 0, dy = 0, vx = 0, vy = 0;
        double X = 0, Y = 0, syvyys = 0, osuma = 0;
        int emo = -2;
    };
    std::array<Keho, 6> k {};
    template<class P> void koti (int i, int emo, const P& q)
    {
        auto& b = k[i];
        if (b.emo != emo) b = {};
        b.emo = emo;
        b.r = std::clamp (33 - 5 * std::log2 (q.suhde), 17., 39.);
        b.massa = b.r * b.r / 900;
        if (emo < 0)
        {
            b.x = 56 + 830 * q.a.kes;
            b.y = pintaY + (1 - q.a.maa) * (428 - pintaY - 34);
            return;
        }
        const auto& e = k[emo];
        const double d = b.r + e.r + 4 + (1 - q.a.maa) * 256.8;
        const double kulma = -2.92159265359 + q.a.kes * 2.70159265359;
        b.x = std::clamp (e.x + std::cos (kulma) * d, b.r + 6, 1094 - b.r);
        b.y = std::clamp (e.y + std::sin (kulma) * d, b.r + 8, pintaY - .7 * b.r);
    }
    void aja (double dt, double veto, double pinta, double liike, const Liike& l)
    {
        for (size_t i = 0; i < k.size(); ++i)
        {
            auto& b = k[i];
            if (b.emo == -2) continue;
            const double x = b.x + liike * l.a[i] * 76;
            const double y = b.y + liike * l.s[i] * (b.emo < 0 ? 20 : 54);
            const double ay = b.emo < 0 ? pintaY : k[b.emo].y;
            const double ax = b.emo < 0 ? 550 : k[b.emo].x;
            // Vaimennettu jousi ja vetovoima. Kevyempi pallo reagoi nopeammin.
            b.vx += dt * (veto * 14 * (ax - x) - 48 * b.dx - 6 * b.vx) / b.massa;
            b.vy += dt * (veto * 24 * (ay - y) - 48 * b.dy - 6 * b.vy) / b.massa;
            b.dx = std::clamp (b.dx + dt * b.vx, -180., 180.);
            b.dy = std::clamp (b.dy + dt * b.vy, -180., 180.);
            b.X = std::clamp (x + b.dx, b.r, 1100 - b.r);
            b.Y = std::clamp (y + b.dy, b.r, 428 - b.r);
            if (b.emo >= 0)
            {
                b.Y = std::min (b.Y, pintaY - b.r);
                b.Y += pinta * (pintaY + b.r - b.Y);
                b.syvyys = std::clamp ((b.Y - pintaY + b.r) / (2 * b.r), 0., 1.);
            }
            b.osuma *= std::exp (-dt / .09);
        }
        // Kontaktit näkyvien säteiden mukaan. Voima sammuu pehmeästi irrotessa.
        for (size_t i = 0; i < k.size(); ++i) for (size_t j = 0; j < i; ++j)
        {
            auto& a = k[i]; auto& b = k[j];
            if (a.emo == -2 || b.emo == -2) continue;
            double x = a.X - b.X, y = a.Y - b.Y;
            if (x*x + y*y >= (a.r+b.r)*(a.r+b.r)) continue;
            if (x*x+y*y < 1e-10) x = .001;
            const double d = std::sqrt (x*x+y*y);
            x /= d; y /= d;
            const double u = (b.vx-a.vx)*x + (b.vy-a.vy)*y;
            const double f = dt * veto * std::max (0., 360 * (a.r+b.r-d) + 10*u);
            a.vx += x*f/a.massa; a.vy += y*f/a.massa;
            b.vx -= x*f/b.massa; b.vy -= y*f/b.massa;
            const double h = veto * std::clamp (u / 180., 0., 1.);
            a.osuma = std::max (a.osuma,h); b.osuma = std::max (b.osuma,h);
        }
    }
};
}
