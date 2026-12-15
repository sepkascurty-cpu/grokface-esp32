// Adapter: maps GrokFace virtual 240x240 space onto an Adafruit_GFX display.
#pragma once
#include <Adafruit_GFX.h>
#include "GrokFace.h"

struct GfxAdapter {
  Adafruit_GFX* gfx;
  uint16_t fg, bg;
  float scale; int ox, oy;
  int X(int x) const { return ox + (int)(x * scale); }
  int Y(int y) const { return oy + (int)(y * scale); }
  int S(int v) const { int r = (int)(v * scale); return r < 1 ? 1 : r; }
};

inline grokface::Canvas makeCanvas(GfxAdapter* a) {
  grokface::Canvas c;
  c.ctx = a;
  c.clear = [](void* ctx){ auto* a=(GfxAdapter*)ctx; a->gfx->fillScreen(a->bg); };
  c.fillCircle = [](void* ctx,int x,int y,int r){ auto* a=(GfxAdapter*)ctx;
    a->gfx->fillCircle(a->X(x), a->Y(y), a->S(r), a->fg); };
  c.fillRoundRect = [](void* ctx,int x,int y,int w,int h,int r){ auto* a=(GfxAdapter*)ctx;
    a->gfx->fillRoundRect(a->X(x), a->Y(y), a->S(w), a->S(h), a->S(r), a->fg); };
  c.line = [](void* ctx,int x0,int y0,int x1,int y1,int th){ auto* a=(GfxAdapter*)ctx;
    for(int i=-th/2;i<=th/2;i++)
      a->gfx->drawLine(a->X(x0), a->Y(y0)+a->S(i), a->X(x1), a->Y(y1)+a->S(i), a->fg); };
  c.arc = [](void* ctx,int x,int y,int r,int s,int e,int th){ auto* a=(GfxAdapter*)ctx;
    for(int d=s; d<=e; d+=4){
      float rad = d * 3.14159f / 180.0f;
      int px = x + (int)(r * cosf(rad)), py = y + (int)(r * sinf(rad));
      a->gfx->fillCircle(a->X(px), a->Y(py), a->S(th/2), a->fg);
    } };
  return c;
}
