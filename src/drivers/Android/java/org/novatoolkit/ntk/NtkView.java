//
// Shows NTK's windows and hands over touches, keys and text.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
package org.novatoolkit.ntk;

import android.content.Context;
import android.graphics.*;
import android.os.*;
import android.text.Editable;
import android.text.InputType;
import android.text.Selection;
import android.view.*;
import android.view.accessibility.AccessibilityNodeProvider;
import android.view.inputmethod.*;

final class NtkView extends SurfaceView implements SurfaceHolder.Callback {
  // ------------------------------------------------------------------ n_android_jni.cxx
  static native void size(int w, int h, int l, int t, int r, int b, int ime, float density);
  static native void redraw();
  static native void touch(int id, int action, float x, float y, long ms);
  static native void pen(int action, float x, float y, int button, boolean eraser, float pressure, float tiltX, float tiltY, int meta, long ms);
  static native void mouse(int action, float x, float y, int buttons, int button, int meta, long ms);
  static native void wheel(float x, float y, float dx, float dy);
  static native void key(boolean down, int code, int letter, int meta);
  static native void text(String s);
  static native void delete(int before, int after);
  static native void edited(int serial);         // comes back with around()

  private int left, top, right, bottom, ime, width, height;  // what the system covers, and the size
  private boolean ready = false;
  private final NtkReader reader;

  NtkView(Context c) {
    super(c);
    getHolder().addCallback(this);
    getHolder().setFormat(PixelFormat.OPAQUE);
    setFocusable(true);
    setFocusableInTouchMode(true);
    setDefaultFocusHighlightEnabled(false);
    reader = new NtkReader(this);
  }

  @Override public void surfaceCreated(SurfaceHolder h) { }
  @Override public void surfaceChanged(SurfaceHolder h, int format, int w, int ht) {
    synchronized (this) { ready = true; }
    width = w; height = ht;
    report();
    redraw();
  }
  @Override public void surfaceDestroyed(SurfaceHolder h) { synchronized (this) { ready = false; } }

  @Override public WindowInsets onApplyWindowInsets(WindowInsets i) {
    if (Build.VERSION.SDK_INT >= 30) {
      Insets a = i.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
      left = a.left; top = a.top; right = a.right; bottom = a.bottom;
      ime = i.getInsets(WindowInsets.Type.ime()).bottom;
    } else {
      left = i.getSystemWindowInsetLeft(); top = i.getSystemWindowInsetTop();
      right = i.getSystemWindowInsetRight(); bottom = i.getSystemWindowInsetBottom();
    }
    report();
    return i;
  }

  private void report() {
    if (width > 0) size(width, height, left, top, right, bottom, ime, getResources().getDisplayMetrics().density);
  }

  // ------------------------------------------------------------------ from NTK's thread

  private final Paint paint = new Paint(), under = new Paint(Paint.ANTI_ALIAS_FLAG);
  private final Path hole = new Path();
  private final RectF to = new RectF();

  // For each window: left, top, right, bottom, the same four of what may be seen of it,
  // how dark what is below gets (0...255), shadow in pixels, round corners, opacity (0...255).
  // Returns false if there is nothing to draw on now.
  boolean present(NtkCanvas[] windows, int[] at, int n, int background) {
    synchronized (this) {
      if (!ready) return false;
      Surface s = getHolder().getSurface();
      Canvas c;
      try { c = s.lockHardwareCanvas(); } catch (RuntimeException e) { return false; }
      if (c == null) return false;
      try {
        c.setDensity(Bitmap.DENSITY_NONE);
        c.drawColor(background);
        for (int i = 0; i < n; i++) {
          int k = i * 12, l = at[k], t = at[k + 1], round = at[k + 10], shade = at[k + 9];
          Bitmap b = windows[i].bitmap;
          if (at[k + 8] > 0) c.drawColor(at[k + 8] << 24);
          if (shade > 0 && Build.VERSION.SDK_INT >= 28) {
            under.setColor(0xff000000);
            under.setShadowLayer(shade, 0, shade / 3f, 0x60000000);
            to.set(l, t, at[k + 2], at[k + 3]);
            c.save();
            hole.rewind();
            hole.addRoundRect(to, round, round, Path.Direction.CW);
            c.clipOutPath(hole);
            c.drawRoundRect(to, round, round, under);
            c.restore();
          }
          c.save();
          c.clipRect(at[k + 4], at[k + 5], at[k + 6], at[k + 7]);
          paint.setAlpha(at[k + 11]);
          c.drawBitmap(b, l, t, paint);
          c.restore();
        }
      } finally { s.unlockCanvasAndPost(c); }
      return true;
    }
  }

  private volatile int kind = 0;                 // of text, 0: none wanted

  // The keyboard works on its own copy of the text. What it changes there is
  // sent to NTK; what NTK has then comes back with around().
  private final Editable copy = Editable.Factory.getInstance().newEditable("");
  private int serial = 0;                        // of the last change sent

  // What the keyboard should know: 0 hide it, 1 text, 2 several lines, 3 password, 4 whole number, 5 number
  void keyboard(int what, boolean again) {
    post(() -> {
      InputMethodManager m = (InputMethodManager)getContext().getSystemService(Context.INPUT_METHOD_SERVICE);
      boolean other = what != kind;
      kind = what;
      if (what == 0) { m.hideSoftInputFromWindow(getWindowToken(), 0); m.restartInput(this); return; }
      requestFocus();
      if (other || again) { m.restartInput(this); m.showSoftInput(this, 0); }
    });
  }

  void around(String b, String a, String s, int serial) {
    post(() -> {
      if (serial != this.serial) return;         // it doesn't know the newest changes yet
      String now = b + s + a;
      int from = b.length(), to = from + s.length();
      InputMethodManager m = (InputMethodManager)getContext().getSystemService(Context.INPUT_METHOD_SERVICE);
      boolean same = now.contentEquals(copy);
      if (!same) {                               // NTK doesn't take everything; and it has other ways to change it
        boolean busy = BaseInputConnection.getComposingSpanStart(copy) >= 0;
        BaseInputConnection.removeComposingSpans(copy);
        copy.replace(0, copy.length(), now);
        Selection.setSelection(copy, from, to);
        if (busy) m.restartInput(this);
      } else if (Selection.getSelectionStart(copy) != from || Selection.getSelectionEnd(copy) != to) Selection.setSelection(copy, from, to);
      m.updateSelection(this, from, to, BaseInputConnection.getComposingSpanStart(copy), BaseInputConnection.getComposingSpanEnd(copy));
    });
  }

  private final class Typing extends BaseInputConnection {
    private String was = "";                     // before a change
    private int from, to, depth = 0;
    Typing() { super(NtkView.this, true); }
    @Override public Editable getEditable() { return copy; }
    @Override public boolean beginBatchEdit() {
      if (depth++ == 0) {
        was = copy.toString();
        from = Math.max(0, Math.min(Selection.getSelectionStart(copy), Selection.getSelectionEnd(copy)));
        to = Math.max(from, Math.max(Selection.getSelectionStart(copy), Selection.getSelectionEnd(copy)));
      }
      return true;
    }
    @Override public boolean endBatchEdit() {
      if (depth == 0 || --depth > 0) return depth > 0;
      String now = copy.toString();
      int cursor = to;                           // where NTK has it, in what is in "now" by then
      if (!now.equals(was)) {
        int most = Math.min(was.length(), now.length()), head = 0, tail = 0;
        while (head < Math.min(from, most) && was.charAt(head) == now.charAt(head)) head++;
        while (tail < Math.min(was.length() - to, most - head) && was.charAt(was.length() - 1 - tail) == now.charAt(now.length() - 1 - tail)) tail++;
        if (head > 0 && Character.isHighSurrogate(was.charAt(head - 1))) head--;            // not through an emoji
        if (tail > 0 && Character.isLowSurrogate(was.charAt(was.length() - tail))) tail--;
        String put = now.substring(head, now.length() - tail);
        int back = was.codePointCount(head, from), on = was.codePointCount(to, was.length() - tail);
        if (from != to && (back > 0 || on > 0 || put.isEmpty())) NtkView.delete(1, 0);      // what is selected
        if (back > 0 || on > 0) NtkView.delete(back, on);
        if (!put.isEmpty()) NtkView.text(put);
        cursor = head + put.length();
      }
      int want = Math.max(0, Math.min(Selection.getSelectionEnd(copy), now.length()));
      if (!now.equals(was) || (want != to && Selection.getSelectionStart(copy) == want)) {
        int steps = now.codePointCount(Math.min(want, cursor), Math.max(want, cursor));
        int code = want < cursor ? KeyEvent.KEYCODE_DPAD_LEFT : KeyEvent.KEYCODE_DPAD_RIGHT;
        for (int i = 0; i < steps; i++) { key(true, code, 0, 0); key(false, code, 0, 0); }
        edited(++serial);
      }
      return false;
    }
    // BaseInputConnection doesn't put all of them in a batch
    @Override public boolean setComposingText(CharSequence s, int c) { beginBatchEdit(); super.setComposingText(s, c); endBatchEdit(); return true; }
    @Override public boolean commitText(CharSequence s, int c) { beginBatchEdit(); super.commitText(s, c); endBatchEdit(); return true; }
    @Override public boolean setSelection(int a, int b) { beginBatchEdit(); super.setSelection(a, b); endBatchEdit(); return true; }
    @Override public boolean deleteSurroundingText(int b, int a) {
      if (kind == 3 && copy.length() == 0) { for (int i = 0; i < b; i++) NtkView.delete(1, 0); return true; }     // we aren't told passwords
      beginBatchEdit(); super.deleteSurroundingText(b, a); endBatchEdit();
      return true;
    }
    @Override public boolean deleteSurroundingTextInCodePoints(int b, int a) {
      if (kind == 3 && copy.length() == 0) { NtkView.delete(b, a); return true; }
      beginBatchEdit(); super.deleteSurroundingTextInCodePoints(b, a); endBatchEdit();
      return true;
    }
    @Override public boolean performEditorAction(int action) {
      key(true, KeyEvent.KEYCODE_ENTER, '\n', 0);
      key(false, KeyEvent.KEYCODE_ENTER, '\n', 0);
      keyboard(0, false);
      return true;
    }
    @Override public boolean performContextMenuAction(int id) {
      int k = id == android.R.id.selectAll ? KeyEvent.KEYCODE_A : id == android.R.id.copy ? KeyEvent.KEYCODE_C
            : id == android.R.id.cut ? KeyEvent.KEYCODE_X : id == android.R.id.paste ? KeyEvent.KEYCODE_V : 0;
      if (k == 0) return false;
      key(true, k, 0, KeyEvent.META_CTRL_ON);
      key(false, k, 0, KeyEvent.META_CTRL_ON);
      return true;
    }
  }

  void pointer(int type) { post(() -> { if (Build.VERSION.SDK_INT >= 24) setPointerIcon(PointerIcon.getSystemIcon(getContext(), type)); }); }
  void buzz() { post(() -> performHapticFeedback(HapticFeedbackConstants.LONG_PRESS)); }
  void beep() { post(() -> playSoundEffect(SoundEffectConstants.CLICK)); }

  // ------------------------------------------------------------------ events

  private static boolean isMouse(MotionEvent e) { return e.getToolType(0) == MotionEvent.TOOL_TYPE_MOUSE; }

  private static int buttons(MotionEvent e) {
    int b = e.getButtonState(), r = 0;
    if ((b & (MotionEvent.BUTTON_PRIMARY | MotionEvent.BUTTON_STYLUS_PRIMARY)) != 0) r |= 1;
    if ((b & MotionEvent.BUTTON_TERTIARY) != 0) r |= 2;
    if ((b & (MotionEvent.BUTTON_SECONDARY | MotionEvent.BUTTON_STYLUS_SECONDARY)) != 0) r |= 4;
    return r;
  }

  private int held = 0;                          // mouse buttons
  private void mouse(MotionEvent e) {
    int now = buttons(e), changed = now ^ held;
    if (e.getActionMasked() == MotionEvent.ACTION_DOWN && now == 0) now = changed = 1;
    if (e.getActionMasked() == MotionEvent.ACTION_UP || e.getActionMasked() == MotionEvent.ACTION_CANCEL) { now = 0; changed = held; }
    for (int i = 0; i < 3; i++)
      if ((changed & 1 << i) != 0)
        mouse((now & 1 << i) != 0 ? 1 : 2, e.getX(), e.getY(), now, i + 1, e.getMetaState(), e.getEventTime());
    held = now;
    if (changed == 0) mouse(0, e.getX(), e.getY(), now, 0, e.getMetaState(), e.getEventTime());
  }

  // A pen: presses like a mouse, and tells how hard
  private static boolean isPen(MotionEvent e) {
    int t = e.getToolType(0);
    return t == MotionEvent.TOOL_TYPE_STYLUS || t == MotionEvent.TOOL_TYPE_ERASER;
  }
  private int penButton = 0;
  private void pen(int action, float x, float y, float pressure, float tilt, float direction, MotionEvent e) {
    double lean = Math.sin(tilt);                // 0 upright; the direction is 0 when it points up
    float tx = (float)Math.toDegrees(Math.atan2(Math.sin(direction) * lean, Math.cos(tilt)));
    float ty = (float)Math.toDegrees(Math.atan2(-Math.cos(direction) * lean, Math.cos(tilt)));
    pen(action, x, y, penButton, e.getToolType(0) == MotionEvent.TOOL_TYPE_ERASER, pressure, tx, ty, e.getMetaState(), e.getEventTime());
  }
  private void pen(MotionEvent e, int action) {
    pen(action, e.getX(), e.getY(), e.getPressure(), e.getAxisValue(MotionEvent.AXIS_TILT), e.getOrientation(), e);
  }
  private void pen(MotionEvent e) {
    switch (e.getActionMasked()) {
      case MotionEvent.ACTION_DOWN:
        penButton = (e.getButtonState() & (MotionEvent.BUTTON_STYLUS_PRIMARY | MotionEvent.BUTTON_SECONDARY)) != 0 ? 3 : 1;
        requestUnbufferedDispatch(e);
        pen(e, 0);
        pen(e, 1);
        break;
      case MotionEvent.ACTION_MOVE:              // several places come at once
        for (int h = 0; h < e.getHistorySize(); h++)
          pen(0, e.getHistoricalX(h), e.getHistoricalY(h), e.getHistoricalPressure(h),
              e.getHistoricalAxisValue(MotionEvent.AXIS_TILT, h), e.getHistoricalOrientation(h), e);
        pen(e, 0);
        break;
      case MotionEvent.ACTION_UP: case MotionEvent.ACTION_CANCEL:
        if (penButton != 0) pen(e, 2);
        penButton = 0;
        break;
      case MotionEvent.ACTION_HOVER_ENTER: case MotionEvent.ACTION_HOVER_MOVE:
        pen(0, e.getX(), e.getY(), 0, e.getAxisValue(MotionEvent.AXIS_TILT), e.getOrientation(), e);
        break;
      case MotionEvent.ACTION_HOVER_EXIT:        // also comes right before it touches
        if (penButton == 0) pen(e, 3);
        break;
    }
  }

  @Override public boolean onTouchEvent(MotionEvent e) {
    if (isMouse(e)) { mouse(e); return true; }
    if (isPen(e)) { pen(e); return true; }
    int a = e.getActionMasked(), i = e.getActionIndex();
    long t = e.getEventTime();
    if (a == MotionEvent.ACTION_DOWN || a == MotionEvent.ACTION_POINTER_DOWN) touch(e.getPointerId(i), 0, e.getX(i), e.getY(i), t);
    else if (a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_POINTER_UP) touch(e.getPointerId(i), 2, e.getX(i), e.getY(i), t);
    else if (a == MotionEvent.ACTION_CANCEL) touch(0, 3, e.getX(), e.getY(), t);
    else if (a == MotionEvent.ACTION_MOVE)
      for (int k = 0; k < e.getPointerCount(); k++) touch(e.getPointerId(k), 1, e.getX(k), e.getY(k), t);
    return true;
  }

  @Override public boolean onGenericMotionEvent(MotionEvent e) {
    if (!e.isFromSource(InputDevice.SOURCE_CLASS_POINTER)) return super.onGenericMotionEvent(e);
    if (e.getActionMasked() == MotionEvent.ACTION_SCROLL)
      wheel(e.getX(), e.getY(), e.getAxisValue(MotionEvent.AXIS_HSCROLL), e.getAxisValue(MotionEvent.AXIS_VSCROLL));
    else mouse(e);
    return true;
  }

  @Override public boolean onHoverEvent(MotionEvent e) {
    if (reader.hover(e)) return true;            // a screen reader feels its way
    if (isMouse(e) && e.getActionMasked() != MotionEvent.ACTION_HOVER_EXIT) mouse(e);
    else if (isPen(e)) pen(e);
    return true;
  }

  private static boolean ours(int code) {        // not the volume keys, and so on
    return code != KeyEvent.KEYCODE_BACK && code != KeyEvent.KEYCODE_HOME && !KeyEvent.isMediaSessionKey(code) &&
           code != KeyEvent.KEYCODE_VOLUME_UP && code != KeyEvent.KEYCODE_VOLUME_DOWN && code != KeyEvent.KEYCODE_VOLUME_MUTE &&
           code != KeyEvent.KEYCODE_POWER && code != KeyEvent.KEYCODE_CAMERA;
  }
  private int accent = 0;                        // a dead key
  @Override public boolean onKeyDown(int code, KeyEvent e) {
    if (!ours(code)) return super.onKeyDown(code, e);
    int letter = e.getUnicodeChar();
    if ((letter & KeyCharacterMap.COMBINING_ACCENT) != 0) {
      accent = letter & KeyCharacterMap.COMBINING_ACCENT_MASK;
      return true;
    }
    if (accent != 0 && letter != 0) {
      int both = KeyEvent.getDeadChar(accent, letter);
      if (both != 0) letter = both;
      accent = 0;
    }
    key(true, code, letter, e.getMetaState());
    return true;
  }
  @Override public boolean onKeyUp(int code, KeyEvent e) {
    if (!ours(code)) return super.onKeyUp(code, e);
    key(false, code, e.getUnicodeChar() & KeyCharacterMap.COMBINING_ACCENT_MASK, e.getMetaState());
    return true;
  }
  @Override public boolean onKeyMultiple(int code, int n, KeyEvent e) {
    if (code == KeyEvent.KEYCODE_UNKNOWN && e.getCharacters() != null) { text(e.getCharacters()); return true; }
    return super.onKeyMultiple(code, n, e);
  }

  // ------------------------------------------------------------------ text from keyboards that aren't there

  @Override public boolean onCheckIsTextEditor() { return kind != 0; }

  @Override public InputConnection onCreateInputConnection(EditorInfo out) {
    if (kind == 0) return null;
    out.inputType = kind == 3 ? InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD
                  : kind == 4 ? InputType.TYPE_CLASS_NUMBER | InputType.TYPE_NUMBER_FLAG_SIGNED
                  : kind == 5 ? InputType.TYPE_CLASS_NUMBER | InputType.TYPE_NUMBER_FLAG_SIGNED | InputType.TYPE_NUMBER_FLAG_DECIMAL
                  : InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_AUTO_CORRECT | InputType.TYPE_TEXT_FLAG_CAP_SENTENCES
                    | (kind == 2 ? InputType.TYPE_TEXT_FLAG_MULTI_LINE : 0);
    out.imeOptions = EditorInfo.IME_FLAG_NO_EXTRACT_UI | EditorInfo.IME_FLAG_NO_FULLSCREEN
                   | (kind == 2 ? EditorInfo.IME_ACTION_NONE : EditorInfo.IME_ACTION_DONE);
    out.initialSelStart = Math.max(0, Selection.getSelectionStart(copy));
    out.initialSelEnd = Math.max(0, Selection.getSelectionEnd(copy));
    return new Typing();
  }

  @Override public AccessibilityNodeProvider getAccessibilityNodeProvider() { return reader; }
  void readerEvent(int what, int id) { post(() -> reader.event(what, id)); }
}
