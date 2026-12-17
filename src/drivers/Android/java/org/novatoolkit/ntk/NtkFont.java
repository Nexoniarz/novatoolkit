//
// A font, for N_Android_Graphics_Driver.cxx.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
package org.novatoolkit.ntk;

import android.graphics.*;

final class NtkFont {
  final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.SUBPIXEL_TEXT_FLAG | Paint.LINEAR_TEXT_FLAG);
  private final float size;

  // family: one of Android's ("sans-serif"), or a font file. weight: 100...1000
  NtkFont(String family, int weight, boolean italic, float size) {
    this.size = size;
    Typeface t = null;
    if (family.startsWith("/")) {
      try {
        t = new Typeface.Builder(family).setFontVariationSettings("'wght' " + weight + ", 'ital' " + (italic ? 1 : 0)).build();
      } catch (RuntimeException e) { }
      if (t != null && italic) paint.setTextSkewX(-0.2f);     // this file has no slanted letters
      if (t == null) family = "sans-serif";
    }
    if (t == null) t = Typeface.create(family, weight >= 600 ? (italic ? Typeface.BOLD_ITALIC : Typeface.BOLD)
                                                             : (italic ? Typeface.ITALIC : Typeface.NORMAL));
    paint.setTypeface(t);
    paint.setHinting(Paint.HINTING_OFF);
  }

  float[] metrics() {
    paint.setTextSize(size);
    Paint.FontMetrics m = paint.getFontMetrics();
    return new float[] { -m.ascent, m.descent };
  }

  float measure(String s) {
    paint.setTextSize(size);
    return paint.measureText(s);
  }

  float[] extents(String s) {                                 // of the ink
    Rect r = new Rect();
    paint.setTextSize(size * 8);                              // it counts in whole pixels
    paint.getTextBounds(s, 0, s.length(), r);
    return new float[] { r.left / 8f, r.top / 8f, r.width() / 8f, r.height() / 8f };
  }
}
