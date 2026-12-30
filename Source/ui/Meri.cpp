#include "Meri.h"
using namespace juce; using namespace pm::ui;
static bool S_karkea = false;      // pikselimaisemassa aallot piirretään erikseen rasteroinnin jälkeen
static constexpr float kPi2 = MathConstants<float>::twoPi;

pm::Param Meri::asetelma (int ab) const
{
    auto p = proc.nykyinen(); static const char* n[2][3] = { { "maa", "kes", "ros" }, { "maab", "kesb", "rosb" } };
    for (int i = 0; i < pm::kPalloja; ++i) p.p[(size_t) i].a = { proc.get (s (i, n[ab][0])), proc.get (s (i, n[ab][1])), proc.get (s (i, n[ab][2])) }; return p;
}
Point<float> Meri::koti (const pm::Param& p, int i) const
{
    const auto& q = p.p[(size_t) i]; const int e = pm::emo (p.p, i); const float W = (float) getWidth(), H = (float) getHeight(), v = vesi();
    if (e < 0) return { kVasen + (float) q.a.kes * (W - kVasen - kOikea), v + (1 - (float) q.a.maa) * (H - v - 34) };
    const auto o = koti (p, e); const float r = sade (q.suhde), d = r + sade (p.p[(size_t) e].suhde) + 4 + (1 - (float) q.a.maa) * ulottuma(), k = -MathConstants<float>::pi + 0.22f + (float) q.a.kes * (MathConstants<float>::pi - 0.44f);
    return { jlimit (r + 6, W - r - 6, o.x + std::cos (k) * d), jlimit (r + 8, v - r * 0.7f, o.y + std::sin (k) * d) };
}
Point<float> Meri::paikka (const pm::Param& p, int i) const
{
    if (veto < 0 && (p.meri > 0 || p.pinta > 0) && proc.meriX[i].load() > 0)
        return { proc.meriX[i].load() * getWidth() / 1100.f, proc.meriY[i].load() * getHeight() / 428.f };
    auto k = koti (p, i); const int e = pm::emo (p.p, i); const float m = (float) p.vuovesi, S = proc.liikeS[(size_t) i], A = proc.liikeA[(size_t) i], u = (float) std::sin (aika * 1.1 + i * 1.7);
    const float r = sade (p.p[(size_t) i].suhde); if (e < 0) return { k.x + A * m * 26, k.y + S * m * 14 + u * 2.2f };
    const auto o = koti (p, e); const float dx = o.x - k.x, dy = o.y - k.y, d = jmax (1.0f, std::hypot (dx, dy)), vara = jmax (6.0f, jmin (34.0f, (d - sade (p.p[(size_t) i].suhde) - sade (p.p[(size_t) e].suhde)) * 0.9f + 8)), x = S * m * vara, y = A * m * 26;
    return { jlimit (r + 4, (float) getWidth() - r - 4, k.x + dx / d * x - dy / d * y), jlimit (r + 4, vesi() + 10, k.y + dy / d * x + dx / d * y + u * 3) };
}
// Sama FM kuin moottorissa, yhden hetken kuvana. x = perussävelen kierroksia
double Meri::aalto (const pm::Param& p, int i, double x) const
{
    double m = 0; const auto& q = p.p[(size_t) i]; for (int k = 0; k < pm::kPalloja; ++k) if (p.p[(size_t) k].on && k != i && pm::emo (p.p, k) == i) { const auto& b = p.p[(size_t) k]; m += aalto (p, k, x) * pm::maaraIndeksi (b.a.maa, b.suhde) * pm::kirkkausKerroin (p.kirkkaus) * jmax (0.0, 1 + p.vuovesi * 0.9 * (double) proc.liikeS[(size_t) k]) / kPi2; }
    double ph = x * q.suhde + jmin (2.4, m) + aika * 0.12; ph = p.vanha ? std::floor (ph * 32) / 32 : ph; double y = pm::aalto (q.aalto, ph); if (q.a.ros > 0.01) y = pm::aalto (q.aalto, ph + q.a.ros * q.a.ros * 0.45 * y); return p.vanha ? std::round (y * 5) / 5 : y;
}

static Colour sekoita (const std::array<uint32, 3>& c, float k) { return k < 0.5f ? Colour (c[0]).interpolatedWith (Colour (c[1]), k * 2) : Colour (c[1]).interpolatedWith (Colour (c[2]), k * 2 - 1); }
void Meri::maalaaTausta (Graphics& g)
{
    // Kirkkaus on vuorokaudenaika: yö, auringonlasku, aamu
    const float W = (float) getWidth(), H = (float) getHeight(), v = vesi(), k = (float) proc.get ("kir");
    ColourGradient t (sekoita ({ 0xff0a1030, 0xff2a1c3d, 0xff3d5f96 }, k), 0, 0, sekoita ({ 0xff4f6f9c, 0xffffc79a, 0xffffe3b4 }, k), 0, v, false); t.addColour (0.55, sekoita ({ 0xff1b2857, 0xff7b3f63, 0xffa97d9f }, k)); t.addColour (0.85, sekoita ({ 0xff33518a, 0xffe08573, 0xfff5ad8c }, k)); g.setGradientFill (t); g.fillRect (0.0f, 0.0f, W, v + 20);
    Random r (7); for (int i = 0; i < 120; ++i) { const float x = r.nextFloat() * W, y = std::pow (r.nextFloat(), 1.5f) * v * 0.75f, s = 0.8f + r.nextFloat() * 1.6f; g.setColour (Colours::white.withAlpha ((1 - y / v) * (0.3f + 0.6f * r.nextFloat()) * jlimit (0.0f, 1.0f, 1.5f - 1.35f * k))); g.fillEllipse (x, y, s, s); }
    const float R = H * 0.15f, ay = v + R * 1.35f - k * R * 3.0f; { Graphics::ScopedSaveState ss (g); g.reduceClipRegion (Rectangle<float> (0, 0, W, v + 3).getSmallestIntegerContainer()); g.setGradientFill (ColourGradient (Colour (0xffffe6c4).withAlpha (jmin (0.35f, k * 0.9f)), W * 0.8f, ay, Colour (0x00ffe6c4), W * 0.8f, ay - R * 2.6f, true)); g.fillEllipse (Rectangle<float> (R * 5.2f, R * 5.2f).withCentre ({ W * 0.8f, ay })); g.setColour (sekoita ({ 0xffffc79a, 0xffffe6c4, 0xfffff4dc }, k)); g.fillEllipse (Rectangle<float> (2 * R, 2 * R).withCentre ({ W * 0.8f, ay })); }
    if (k < 0.45f) { const float a = jlimit (0.0f, 1.0f, (0.45f - k) * 3.2f), m = H * 0.055f; Path p; p.addEllipse (Rectangle<float> (2 * m, 2 * m).withCentre ({ W * 0.86f, H * 0.16f })); Path q; q.addEllipse (Rectangle<float> (2 * m, 2 * m).withCentre ({ W * 0.86f - m * 0.55f, H * 0.16f - m * 0.15f })); Graphics::ScopedSaveState ss (g); Path kaikki; kaikki.addRectangle (0.0f, 0.0f, W, H); kaikki.addPath (q); kaikki.setUsingNonZeroWinding (false); g.reduceClipRegion (kaikki); g.setColour (Colour (0xfff4ecd8).withAlpha (a)); g.fillPath (p); }
    // kaksi saarta: kaukainen on vaaleampi
    auto saari = [&] (float x0, float w, float h, Colour c) { Path p; p.startNewSubPath (x0, v + 4); p.cubicTo (x0 + w * 0.2f, v - h * 0.5f, x0 + w * 0.25f, v - h, x0 + w * 0.42f, v - h); p.cubicTo (x0 + w * 0.56f, v - h, x0 + w * 0.58f, v - h * 0.45f, x0 + w * 0.7f, v - h * 0.5f); p.cubicTo (x0 + w * 0.85f, v - h * 0.55f, x0 + w * 0.9f, v, x0 + w, v + 4); g.setColour (c); g.fillPath (p); };
    saari (W * 0.24f, W * 0.30f, H * 0.055f, sekoita ({ 0xff3c5a8c, 0xffc4707a, 0xffd9a3a3 }, k)); saari (-W * 0.03f, W * 0.34f, H * 0.10f, sekoita ({ 0xff22386a, 0xff934a69, 0xffa9788f }, k));
}
void Meri::revontulet (Graphics& g)
{
    if (revo < 0.02f) return; const float W = (float) getWidth(), H = (float) getHeight(); static const Colour c[3] { Colour (0xff6ff0c8), Colour (0xff7fd0ff), Colour (0xfff59ad0) };
    for (int n = 0; n < 3; ++n)
    {
        const float y0 = H * (0.20f + 0.07f * (float) n), kork = H * (0.17f + 0.10f * jmin (1.0f, taso * 2)); Path p; const int M = 40; std::array<Point<float>, 41> o; for (int i = 0; i <= M; ++i) { const float x = (float) i / (float) M; o[(size_t) i] = { x * W, y0 + H * 0.05f * std::sin (x * 7 + (float) aika * (0.21f + 0.06f * (float) n) + (float) n * 2) + H * 0.025f * std::sin (x * 17 - (float) aika * 0.33f) }; }
        p.startNewSubPath (o[0]); for (auto q : o) p.lineTo (q); for (int i = M; i >= 0; --i) p.lineTo (o[(size_t) i].x, o[(size_t) i].y - kork * (0.55f + 0.45f * std::sin ((float) i * 0.43f + (float) aika * 0.5f + (float) n))); p.closeSubPath();
        const float a = jmin (0.42f, revo * (0.24f + 0.5f * jmin (0.6f, taso))); g.setGradientFill (ColourGradient (c[n].withAlpha (a), 0, y0 + H * 0.05f, c[n].withAlpha (0.0f), 0, y0 - kork, false)); g.fillPath (p);
    }
}
void Meri::pallo (Graphics& g, const pm::Param& p, int i, Point<float> c, float alfa, bool peili)
{
    const auto& q = p.p[(size_t) i]; const float r = sade (q.suhde), h = savy (q.suhde), e = jlimit (0.0f, 1.0f, proc.hehku[(size_t) i].load()), o = proc.osuma[(size_t) i] * (float) p.vuovesi, f = peili ? -1.0f : 1.0f, R = r * (1.9f + 0.6f * e + 0.8f * o); auto v = [&] (float s, float b, float a = 1) { return Colour::fromHSL (h, s, b, a * alfa); };
    g.setGradientFill (ColourGradient (v (0.9f, 0.68f, 0.25f + 0.45f * e + 0.3f * o), c.x, c.y, v (0.9f, 0.6f, 0), c.x + R, c.y, true)); g.fillEllipse (Rectangle<float> (2 * R, 2 * R).withCentre (c));
    ColourGradient k (v (0.8f, 0.88f + 0.08f * e), c.x - r * 0.35f, c.y - f * r * 0.45f, Colour::fromHSL (std::fmod (h + 0.05f, 1.0f), 0.55f, 0.24f + 0.08f * e, alfa), c.x + r * 0.75f, c.y + f * r * 0.95f, true); k.addColour (0.42, v (0.62f, 0.52f + 0.14f * e + 0.15f * o)); const auto b = Rectangle<float> (2 * r, 2 * r).withCentre (c); g.setGradientFill (k); g.fillEllipse (b);
    if (peili || S_karkea) return; Path w; const int n = p.vanha ? 48 : 90; const double jaksoa = 2 / q.suhde; for (int x = 0; x <= n; ++x) { const float u = (float) x / (float) n * 2 - 1, y = (float) aalto (p, i, (u + 1) * 0.5 * jaksoa) * r * 0.44f * std::sqrt (jmax (0.0f, 1 - u * u * 0.92f)); const Point<float> z { c.x + u * (r - 2), c.y - y }; if (x) w.lineTo (z); else w.startNewSubPath (z); }
    g.setColour (Colour (0xff201020).withAlpha (0.35f * alfa)); g.strokePath (w, { 3.6f, PathStrokeType::curved, PathStrokeType::rounded }); g.setColour (Colours::white.withAlpha (alfa)); g.strokePath (w, { 1.9f, PathStrokeType::curved, PathStrokeType::rounded });
}
void Meri::maalaa (Graphics& g, bool karkea)
{
    const float W = (float) getWidth(), H = (float) getHeight(), v = vesi(), k = (float) proc.get ("kir"); const auto p = veto >= 0 ? asetelma (muokattava()) : proc.nykyinen(); revontulet (g);
    // veden pinta: syntikan todellinen ulostulo, liipaistu nousevaan nollakohtaan
    const int N = PallomeriProcessor::kNaytto, wp = proc.aaltoP; auto a = [&] (int i) { return proc.aalto[(size_t) ((wp + i) % N)].load(); }; int t0 = 0; for (int i = 1; i < N / 3; ++i) if (a (i - 1) <= 0 && a (i) > 0) { t0 = i; break; } const float kor = 62 / (1 + 1.2f * taso);
    std::array<Point<float>, 276> pinta; for (int i = 0; i <= 275; ++i) { const float x = W * (float) i / 275; const float u = (float) i / 275 * 600; const int j = (int) u; const float y = a (t0 + j) + (a (t0 + j + 1) - a (t0 + j)) * (u - (float) j); pinta[(size_t) i] = { x, v - y * kor + 2.6f * std::sin (x * 0.018f + (float) aika * 0.9f) + 1.4f * std::sin (x * 0.041f - (float) aika * 0.6f) }; }
    Path m; m.startNewSubPath (0, H); for (auto q : pinta) m.lineTo (q); m.lineTo (W, H); m.closeSubPath(); ColourGradient mg (sekoita ({ 0xff4a6690, 0xffc9786f, 0xffe7a78c }, k), 0, v, kPohja, 0, H, false); mg.addColour (0.18, sekoita ({ 0xff2c4a70, 0xff5d5a70, 0xff6f8088 }, k)); mg.addColour (0.55, sekoita ({ 0xff173550, 0xff1f4a55, 0xff2d636b }, k)); g.setGradientFill (mg); g.fillPath (m);
    { const auto c = sekoita ({ 0xfff4ecd8, 0xffffe2be, 0xfffff2d8 }, k); const float x0 = k < 0.3f ? W * 0.86f : W * 0.8f; for (int i = 0; i < 9; ++i) { const float w = H * 0.27f * (1 - (float) i / 12) * (1 + 0.22f * std::sin ((float) aika * 1.3f + (float) i)); g.setColour (c.withAlpha (0.30f - 0.02f * (float) i)); g.fillRoundedRectangle (x0 - w / 2 + 3 * std::sin ((float) aika + (float) i * 1.3f), v + 9 + (float) (i * i) * 1.1f + (float) i * 3, w, 1.8f, 0.9f); } }
    Path vi; for (size_t i = 0; i < pinta.size(); ++i) { if (i) vi.lineTo (pinta[i]); else vi.startNewSubPath (pinta[i]); } g.setColour (sekoita ({ 0xffc7dcff, 0xffffecd2, 0xffffffff }, k).withAlpha (0.55f + 0.35f * jmin (1.0f, taso * 2))); g.strokePath (vi, PathStrokeType (karkea ? 2.6f : 1.6f));

    std::array<Point<float>, pm::kPalloja> P; std::array<int, pm::kPalloja> e {}; for (int i = 0; i < pm::kPalloja; ++i) { e[(size_t) i] = p.p[(size_t) i].on ? pm::emo (p.p, i) : -2; if (e[(size_t) i] > -2) P[(size_t) i] = paikka (p, i); }
    const float al = himmea ? 0.35f : 1.0f;
    for (int i = 0; i < pm::kPalloja; ++i) if (e[(size_t) i] >= 0) { const auto c = P[(size_t) i]; const float y = v + (v - c.y) * 0.45f + 16; if (y < H - 6) { Graphics::ScopedSaveState ss (g); g.reduceClipRegion (Rectangle<int> (0, (int) v + 8, getWidth(), getHeight())); pallo (g, p, i, { c.x + 2.5f * std::sin ((float) aika * 2 + (float) i), y }, 0.16f * al, true); } }
    // toinen asetelma haaleina renkaina
    if (proc.get ("bee") > 0.5 && ! himmea) { double morf = 0; proc.nykyinen (&morf); const auto q = asetelma (morf > 0.5 ? 0 : 1); for (int i = 0; i < pm::kPalloja; ++i) if (e[(size_t) i] > -2) { const float r = sade (q.p[(size_t) i].suhde); const auto c = koti (q, i); g.setColour (Colour::fromHSL (savy (q.p[(size_t) i].suhde), 0.8f, 0.85f, 0.38f)); Path o; o.addEllipse (Rectangle<float> (2 * r, 2 * r).withCentre (c)); const float d[2] { 3, 5 }; Path oo; PathStrokeType (1.3f).createDashedStroke (oo, o, d, 2); g.fillPath (oo); } }
    for (int i = 0; i < pm::kPalloja; ++i) if (e[(size_t) i] >= 0)
    {
        const auto A = P[(size_t) i], B = P[(size_t) e[(size_t) i]]; const float s = (float) p.p[(size_t) i].a.maa, h = savy (p.p[(size_t) i].suhde), kaari = 0.13f * std::sin ((float) aika * 0.8f + (float) i); const Point<float> M { (A.x + B.x) * 0.5f + (B.y - A.y) * kaari, (A.y + B.y) * 0.5f + (A.x - B.x) * kaari }; Path l; l.startNewSubPath (A); l.quadraticTo (M, B); g.setColour (Colour::fromHSL (h, 0.85f, 0.80f, (0.35f + 0.5f * s) * al)); g.strokePath (l, { 1.2f + 6.5f * s * s, PathStrokeType::curved, PathStrokeType::rounded });
        g.setColour (Colours::white.withAlpha (al)); const float f = (float) std::fmod (aika * 0.5 * std::sqrt (p.p[(size_t) i].suhde) + i * 0.3, 1.0), u = 1 - f; g.fillEllipse (Rectangle<float> (3 + 4 * s, 3 + 4 * s).withCentre (A * (u * u) + M * (2 * u * f) + B * (f * f)));
    }
    for (int i = 0; i < pm::kPalloja; ++i) if (e[(size_t) i] > -2) { pallo (g, p, i, P[(size_t) i], al, false); if (i == valittu && ! himmea) { const float r = sade (p.p[(size_t) i].suhde) + 5; g.setColour (Colours::white); g.drawEllipse (Rectangle<float> (2 * r, 2 * r).withCentre (P[(size_t) i]), 2.0f); } }
}
void Meri::paint (Graphics& g)
{
    const bool karkea = proc.get ("moodi") > 0.5; const float k = (float) proc.get ("kir"), S = karkea ? 1.0f / 3 : jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); const int W = getWidth(), H = getHeight();
    if (tausta.isNull() || std::abs (taustaK - k) > 0.002f || std::abs (taustaS - S) > 0.001f) { tausta = Image (Image::RGB, jmax (1, roundToInt ((float) W * S)), jmax (1, roundToInt ((float) H * S)), true); Graphics t (tausta); t.addTransform (AffineTransform::scale (S)); maalaaTausta (t); taustaK = k; taustaS = S; }
    if (! karkea) { g.drawImage (tausta, getLocalBounds().toFloat()); maalaa (g, false); }
    else
    {
        // vanha moodi: sama maisema pieneen kuvaan, vähän värejä ja 4x4-rasteri
        if (pieni.getWidth() != tausta.getWidth() || pieni.getHeight() != tausta.getHeight()) pieni = Image (Image::RGB, tausta.getWidth(), tausta.getHeight(), true);
        { Graphics t (pieni); t.drawImageAt (tausta, 0, 0); t.addTransform (AffineTransform::scale (S)); S_karkea = true; maalaa (t, true); S_karkea = false; }
        { static const int B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; Image::BitmapData d (pieni, Image::BitmapData::readWrite); for (int y = 0; y < d.height; ++y) { auto* r = d.getLinePointer (y); for (int x = 0; x < d.width; ++x, r += d.pixelStride) { const int o = B[(y & 3) * 4 + (x & 3)] * 2 - 15; for (int c = 0; c < 3; ++c) { const int q = jlimit (0, 255, (int) r[c] + o * 36 / 32); r[c] = (uint8) jmin (255, (q * 7 + 127) / 255 * 255 / 7); } } } }
        if (! himmea) pikseliAallot (S);
        g.setImageResamplingQuality (Graphics::lowResamplingQuality); g.drawImage (pieni, getLocalBounds().toFloat());
    }
    if (himmea) return; const auto p = veto >= 0 ? asetelma (muokattava()) : proc.nykyinen(); g.setFont (fontti (14, true));
    for (int i = 0; i < pm::kPalloja; ++i) if (p.p[(size_t) i].on) { const auto c = paikka (p, i); const float r = sade (p.p[(size_t) i].suhde); const auto t = proc.apvts.getParameter (s (i, "suh"))->getCurrentValueAsText(); const auto b = Rectangle<float> (70, 18).withCentre ({ c.x, jmin ((float) H - 10, c.y + r + 15) }); g.setColour (Colour (0xff201020).withAlpha (0.6f)); g.drawText (t, b.translated (0, 1.2f), Justification::centred, false); g.setColour (Colours::white); g.drawText (t, b, Justification::centred, false); }
    if (alla >= 0 || veto >= 0)
    {
        const int i = veto >= 0 ? veto : alla; const bool vs = pm::emo (p.p, i) < 0; const auto ab = sAB (i, "maa"), kb = sAB (i, "kes"); const auto t = (vs ? "taso " : u8 ("määrä ")) + proc.apvts.getParameter (ab)->getCurrentValueAsText() + "   kesto " + proc.apvts.getParameter (kb)->getCurrentValueAsText(); const auto c = paikka (p, i); auto b = Rectangle<float> (220, 24).withCentre ({ jlimit (116.0f, (float) W - 116, c.x), jmax (16.0f, c.y - sade (p.p[(size_t) i].suhde) - 20) });
        g.setColour (kTumma.withAlpha (0.85f)); g.fillRoundedRectangle (b, karkea ? 0.0f : 8.0f); g.setColour (kTeksti); g.drawText (t, b, Justification::centred, false);
    }
}
void Meri::pikseliAallot (float S)
{
    Graphics g (pieni); const auto p = veto >= 0 ? asetelma (muokattava()) : proc.nykyinen();
    for (int i = 0; i < pm::kPalloja; ++i) if (p.p[(size_t) i].on)
    {
        const auto c = paikka (p, i) * S; const int r = roundToInt (sade (p.p[(size_t) i].suhde) * S) - 1, cx = roundToInt (c.x), cy = roundToInt (c.y); int ed = 0;
        for (int x = -r + 1; x < r; ++x) { const float u = (float) x / (float) r; const int y = roundToInt ((float) aalto (p, i, (u + 1) / p.p[(size_t) i].suhde) * (float) r * 0.5f * std::sqrt (jmax (0.0f, 1 - u * u * 0.9f))); if (x == -r + 1) ed = y; const int a = jmin (y, ed), b = jmax (y, ed); g.setColour (Colour (0xff3a1a2c)); g.fillRect (cx + x, cy - b + 1, 1, b - a + 1); g.setColour (Colours::white); g.fillRect (cx + x, cy - b, 1, jmax (1, b - a)); ed = y; }
    }
}
void Meri::askel (double dt)
{
    aika += dt; taso += (proc.taso - taso) * 0.35f; float f = 0; for (int i = 0; i < kfx::kEfektiPaikat; ++i) if (proc.get (kh::ui::fxId (i, "efe")) > 0.5) f += (float) proc.get (kh::ui::fxId (i, "maa")) * (i >= 2 ? 1.3f : 0.5f); revo += (jmin (1.0f, f) - revo) * 0.08f; repaint();
}
int Meri::osuu (Point<float> x) const { const auto p = proc.nykyinen(); int b = -1; float m = 1e9f; for (int i = 0; i < pm::kPalloja; ++i) if (p.p[(size_t) i].on) { const float d = paikka (p, i).getDistanceFrom (x) - sade (p.p[(size_t) i].suhde); if (d < 10 && d < m) { m = d; b = i; } } return b; }
void Meri::sijoita (int i, float x, float y, bool vainEt, bool vainKes)
{
    const auto p = asetelma (muokattava()); const float W = (float) getWidth(), H = (float) getHeight(), v = vesi(); auto alla_ = [&] (int j) { for (int k = j, n = 0; k >= 0 && n < 8; k = pm::emo (p.p, k), ++n) if (k == i) return true; return false; };
    const auto r = sade (p.p[(size_t) i].suhde); int b = -1; const int nyt = pm::emo (p.p, i); float bd = 1e9f; if (y < v - r * 0.35f) for (int j = 0; j < pm::kPalloja; ++j) if (p.p[(size_t) j].on && ! alla_ (j)) { const float d = koti (p, j).getDistanceFrom ({ x, y }) - sade (p.p[(size_t) j].suhde) - (j == nyt ? 44.0f : 0.0f); if (d < bd) { bd = d; b = j; } }
    if ((vainEt || vainKes) && nyt >= 0) b = nyt;
    double maa, kes; if (b < 0) { kes = jlimit (0.0f, 1.0f, (x - kVasen) / (W - kVasen - kOikea)); maa = jlimit (0.0f, 1.0f, 1 - (y - v) / (H - v - 34)); }
    else { const auto o = koti (p, b); float k = std::atan2 (jmin (0.0f, y - o.y), x - o.x); if (k > 0) k = x < o.x ? -MathConstants<float>::pi : 0.0f; kes = jlimit (0.0f, 1.0f, (k + MathConstants<float>::pi - 0.22f) / (MathConstants<float>::pi - 0.44f)); maa = jlimit (0.0f, 1.0f, 1 - (o.getDistanceFrom ({ x, y }) - r - sade (p.p[(size_t) b].suhde) - 4) / ulottuma()); }
    if (b != nyt) proc.set (s (i, "emo"), b + 1); if (! vainKes) proc.set (sAB (i, "maa"), maa); if (! vainEt) proc.set (sAB (i, "kes"), kes);
}
void Meri::mouseDown (const MouseEvent& e)
{
    if (himmea) return; const int i = osuu (e.position); if (i < 0) return; valittu = i; if (valitse) valitse (i);
    if (e.mods.isPopupMenu())
    {
        PopupMenu m, su, aa; const int s0 = (int) proc.get (s (i, "suh")), a0 = (int) proc.get (s (i, "aal")); for (size_t k = 0; k < pm::suhteet().size(); ++k) su.addItem (100 + (int) k, proc.apvts.getParameter (s (i, "suh"))->getAllValueStrings()[(int) k], true, (int) k == s0); for (int k = 0; k < pm::aCount; ++k) aa.addItem (200 + k, u8 (pm::aaltoNimi (k)), true, k == a0);
        m.addSubMenu ("Suhde", su); m.addSubMenu ("Aaltomuoto", aa); m.addSeparator(); m.addItem (1, u8 ("Lisää pallo tähän")); m.addItem (2, "Poista pallo");
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withTargetScreenArea ({ e.getScreenX(), e.getScreenY(), 1, 1 }), [this, i, safe = Component::SafePointer<Meri> (this)] (int x) { if (safe == nullptr || x == 0) return; if (x == 1) { const int n = proc.lisaaPallo (i); if (n >= 0 && valitse) valitse (n); } else if (x == 2) proc.poistaPallo (i); else { proc.talletaPalautus(); proc.set (s (i, x >= 200 ? "aal" : "suh"), x % 100); } }); return;
    }
    proc.talletaPalautus(); const auto k = koti (asetelma (muokattava()), i); tartunta = k - e.position; veto = i; muokkausId[0] = sAB (i, "maa"); muokkausId[1] = sAB (i, "kes"); for (auto& id : muokkausId) proc.apvts.getParameter (id)->beginChangeGesture();
}
void Meri::mouseDrag (const MouseEvent& e) { if (veto < 0) return; const auto q = e.position + tartunta; sijoita (veto, q.x, q.y, e.mods.isShiftDown(), e.mods.isAltDown() || e.mods.isCtrlDown()); }
void Meri::mouseUp (const MouseEvent&) { if (veto >= 0) for (auto& id : muokkausId) proc.apvts.getParameter (id)->endChangeGesture(); veto = -1; }
void Meri::mouseMove (const MouseEvent& e) { alla = himmea ? -1 : osuu (e.position); }
void Meri::mouseDoubleClick (const MouseEvent& e)
{
    if (himmea || osuu (e.position) >= 0) return; const auto p = asetelma (muokattava()); int b = -1; float bd = 1e9f; if (e.position.y < vesi() - 12) for (int j = 0; j < pm::kPalloja; ++j) if (p.p[(size_t) j].on) { const float d = koti (p, j).getDistanceFrom (e.position); if (d < bd) { bd = d; b = j; } }
    const int n = proc.lisaaPallo (b); if (n < 0) return; sijoita (n, e.position.x, e.position.y); for (auto k : { "maa", "kes" }) proc.set (s (n, k) + (muokattava() ? "" : "b"), proc.get (sAB (n, k))); valittu = n; if (valitse) valitse (n);
}
void Meri::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) { const int i = osuu (e.position); if (himmea || i < 0 || std::abs (w.deltaY) < 0.01f) return; valittu = i; if (valitse) valitse (i); const double d = w.deltaY > 0 ? 1 : -1; if (e.mods.isCtrlDown()) proc.set (sAB (i, "ros"), jlimit (0.0, 1.0, proc.get (sAB (i, "ros")) + d * 0.04)); else proc.set (s (i, "suh"), jlimit (0.0, (double) pm::suhteet().size() - 1, proc.get (s (i, "suh")) + d)); }
