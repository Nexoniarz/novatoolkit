//
// What NTK draws on: a bitmap. All numbers are pixels. Called from NTK's thread
// (N_Android_Graphics_Driver.cxx).
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
package org.novatoolkit.ntk;

import android.graphics.*;

final class NtkCanvas {
  final Bitmap bitmap;
  private final Canvas c;
  private final Paint fill = new Paint(), line = new Paint(Paint.ANTI_ALIAS_FLAG), image = new Paint();
  private final Path path = new Path();
  private final Rect from = new Rect(), to = new Rect();
  private static final PorterDuffXfermode REPLACE = new PorterDuffXfermode(PorterDuff.Mode.SRC);

  NtkCanvas(int w, int h) {
    bitmap = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
    bitmap.setDensity(Bitmap.DENSITY_NONE);
    c = new Canvas(bitmap);
    c.setDensity(Bitmap.DENSITY_NONE);
    c.save();
    line.setStyle(Paint.Style.STROKE);
    line.setStrokeWidth(1);
  }

  static Bitmap newBitmap(int w, int h, boolean mask) {
    Bitmap b = Bitmap.createBitmap(w, h, mask ? Bitmap.Config.ALPHA_8 : Bitmap.Config.ARGB_8888);
    b.setDensity(Bitmap.DENSITY_NONE);
    return b;
  }

  // r < l: no clip
  void clip(int l, int t, int r, int b) {
    c.restoreToCount(1);
    c.save();
    if (r >= l) c.clipRect(l, t, r, b);
  }

  void rect(int l, int t, int r, int b, int argb, boolean replace) {
    fill.setColor(argb);
    if (replace) fill.setXfermode(REPLACE);
    c.drawRect(l, t, r, b, fill);
    if (replace) fill.setXfermode(null);
  }

  void pen(float width, int cap, int join, float[] dashes) {
    line.setStrokeWidth(width);
    line.setStrokeCap(cap == 0 ? Paint.Cap.BUTT : cap == 1 ? Paint.Cap.ROUND : Paint.Cap.SQUARE);
    line.setStrokeJoin(join == 0 ? Paint.Join.MITER : join == 1 ? Paint.Join.ROUND : Paint.Join.BEVEL);
    line.setPathEffect(dashes == null ? null : new DashPathEffect(dashes, 0));
  }

  // x, y, x, y...; a NaN pair starts a new part. what: 0 fill, 1 line, 2 closed line
  void path(float[] p, int n, int what, int argb, boolean smooth) {
    path.rewind();
    boolean first = true;
    for (int i = 0; i + 1 < n; i += 2) {
      if (Float.isNaN(p[i])) { if (what != 1 && !first) path.close(); first = true; continue; }
      if (first) path.moveTo(p[i], p[i + 1]); else path.lineTo(p[i], p[i + 1]);
      first = false;
    }
    if (what != 1 && !first) path.close();
    Paint q = what == 0 ? fill : line;
    q.setColor(argb);
    q.setAntiAlias(smooth);
    c.drawPath(path, q);
    q.setAntiAlias(what != 0);
  }

  void text(NtkFont f, String s, float size, float x, float y, float angle, int argb) {
    f.paint.setTextSize(size);
    f.paint.setColor(argb);
    if (angle != 0) { c.save(); c.rotate(angle, x, y); }
    c.drawText(s, x, y, f.paint);
    if (angle != 0) c.restore();
  }

  // The part sx, sy, sw, sh of a bitmap, into l, t, r, b, as far as it lies in the last four.
  // color: a mask is drawn in it; for a picture only its alpha counts.
  void image(Bitmap b, int sx, int sy, int sw, int sh, int l, int t, int r, int bt,
             int cl, int ct, int cr, int cb, int color, boolean smooth) {
    from.set(sx, sy, sx + sw, sy + sh);
    to.set(l, t, r, bt);
    image.setColor(color);
    image.setFilterBitmap(smooth);
    boolean cut = cl > l || ct > t || cr < r || cb < bt;
    if (cut) { c.save(); c.clipRect(cl, ct, cr, cb); }
    c.drawBitmap(b, from, to, image);
    if (cut) c.restore();
  }

  void clear() { c.drawColor(0, PorterDuff.Mode.CLEAR); }
}
