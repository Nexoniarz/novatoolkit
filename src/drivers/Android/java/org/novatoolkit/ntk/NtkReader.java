//
// NTK's widgets for TalkBack and other assistive technology. What they are
// comes from N_Accessible (n_android_a11y.cxx).
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
package org.novatoolkit.ntk;

import android.graphics.Rect;
import android.os.Build;
import android.os.Bundle;
import android.view.MotionEvent;
import android.view.View;
import android.view.accessibility.*;

final class NtkReader extends AccessibilityNodeProvider {
  // id 0 is the view. numbers: role, state, parent, left, top, right, bottom, rows, columns, row, column,
  // has a value, then the ids of the children. texts: name, description, text, class. values: least, most, now.
  static final class Node { int[] numbers; String[] texts; float[] values; }
  static native boolean fill(int id, Node n);
  static native int at(float x, float y);
  static native boolean act(int id, int what, float value, String text);   // 0 click, 1 focus, 2 more, 3 less, 4 value, 5 text, 6 open, 7 close
  static native void listening(boolean on);

  private static final int ENABLED = 1, SHOWING = 4, FOCUSABLE = 8, FOCUSED = 16, CHECKABLE = 32, CHECKED = 64, PRESSED = 128,
      EDITABLE = 256, MULTI_LINE = 2048, SELECTABLE = 1 << 19, SELECTED = 1 << 20, EXPANDABLE = 1 << 22, EXPANDED = 1 << 23;
  private static final int HEADING = 8, PASSWORD = 15, SWITCH = 13;

  private final View view;
  private int reading = -1, under = -1;
  private final AccessibilityManager manager;

  NtkReader(View v) {
    view = v;
    manager = (AccessibilityManager)v.getContext().getSystemService(android.content.Context.ACCESSIBILITY_SERVICE);
    manager.addAccessibilityStateChangeListener(on -> tell());
  }
  private boolean told = false;
  private void tell() { if (told != manager.isEnabled()) { told = !told; try { listening(told); } catch (UnsatisfiedLinkError e) { told = !told; } } }

  @Override public AccessibilityNodeInfo createAccessibilityNodeInfo(int id) {
    tell();
    Node n = new Node();
    boolean host = id == HOST_VIEW_ID;
    if (!fill(host ? 0 : id, n)) return null;
    AccessibilityNodeInfo i = host ? AccessibilityNodeInfo.obtain(view) : AccessibilityNodeInfo.obtain(view, id);
    i.setPackageName(view.getContext().getPackageName());
    for (int k = 12; k < n.numbers.length; k++) i.addChild(view, n.numbers[k]);
    if (host) { view.onInitializeAccessibilityNodeInfo(i); return i; }
    int[] a = n.numbers;
    int st = a[1];
    if (a[2] == 0) i.setParent(view); else i.setParent(view, a[2]);
    int[] at = new int[2];
    view.getLocationOnScreen(at);
    Rect r = new Rect(a[3], a[4], a[5], a[6]);
    i.setBoundsInParent(r);
    r.offset(at[0], at[1]);
    i.setBoundsInScreen(r);
    i.setVisibleToUser((st & SHOWING) != 0);
    i.setEnabled((st & ENABLED) != 0);
    i.setClassName(n.texts[3]);
    if ((st & EDITABLE) != 0 || n.texts[2] != null) {
      i.setText(n.texts[2]);
      i.setHintText(n.texts[0]);
      if ((st & EDITABLE) == 0) i.setContentDescription(n.texts[0] + ", " + n.texts[2]);     // a hint is read in fields only
      i.setEditable((st & EDITABLE) != 0);
      i.setMultiLine((st & MULTI_LINE) != 0);
      i.setPassword(a[0] == PASSWORD);
      if ((st & EDITABLE) != 0) i.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SET_TEXT);
    } else i.setText(n.texts[0]);
    if (n.texts[1] != null && Build.VERSION.SDK_INT >= 28) i.setTooltipText(n.texts[1]);
    if (a[0] == HEADING && Build.VERSION.SDK_INT >= 28) i.setHeading(true);
    i.setCheckable((st & CHECKABLE) != 0);
    i.setChecked((st & (CHECKED | PRESSED)) != 0);
    i.setSelected((st & SELECTED) != 0);
    i.setFocusable((st & FOCUSABLE) != 0);
    i.setFocused((st & FOCUSED) != 0);
    if ((st & FOCUSABLE) != 0) i.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_FOCUS);
    if (n.texts[4] != null || (st & SELECTABLE) != 0) { i.setClickable(true); i.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_CLICK); }
    if ((st & EXPANDABLE) != 0)
      i.addAction((st & EXPANDED) != 0 ? AccessibilityNodeInfo.AccessibilityAction.ACTION_COLLAPSE : AccessibilityNodeInfo.AccessibilityAction.ACTION_EXPAND);
    if (a[11] != 0) {
      i.setRangeInfo(AccessibilityNodeInfo.RangeInfo.obtain(AccessibilityNodeInfo.RangeInfo.RANGE_TYPE_FLOAT, n.values[0], n.values[1], n.values[2]));
      i.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_FORWARD);
      i.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_BACKWARD);
      i.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SET_PROGRESS);
    }
    if (a[7] > 0) i.setCollectionInfo(AccessibilityNodeInfo.CollectionInfo.obtain(a[7], Math.max(1, a[8]), false));
    if (a[9] >= 0) i.setCollectionItemInfo(AccessibilityNodeInfo.CollectionItemInfo.obtain(a[9], 1, a[10], 1, false, (st & SELECTED) != 0));
    boolean here = id == reading;
    i.setAccessibilityFocused(here);
    i.addAction(here ? AccessibilityNodeInfo.AccessibilityAction.ACTION_CLEAR_ACCESSIBILITY_FOCUS : AccessibilityNodeInfo.AccessibilityAction.ACTION_ACCESSIBILITY_FOCUS);
    return i;
  }

  @Override public boolean performAction(int id, int action, Bundle b) {
    if (id == HOST_VIEW_ID) return view.performAccessibilityAction(action, b);
    switch (action) {
      case AccessibilityNodeInfo.ACTION_ACCESSIBILITY_FOCUS:
        if (reading == id) return false;
        reading = id;
        view.invalidate();
        send(AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUSED, id);
        return true;
      case AccessibilityNodeInfo.ACTION_CLEAR_ACCESSIBILITY_FOCUS:
        if (reading != id) return false;
        reading = -1;
        send(AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUS_CLEARED, id);
        return true;
      case AccessibilityNodeInfo.ACTION_CLICK: return act(id, 0, 0, null);
      case AccessibilityNodeInfo.ACTION_FOCUS: return act(id, 1, 0, null);
      case AccessibilityNodeInfo.ACTION_SCROLL_FORWARD: return act(id, 2, 0, null);
      case AccessibilityNodeInfo.ACTION_SCROLL_BACKWARD: return act(id, 3, 0, null);
      case AccessibilityNodeInfo.ACTION_EXPAND: return act(id, 6, 0, null);
      case AccessibilityNodeInfo.ACTION_COLLAPSE: return act(id, 7, 0, null);
      case AccessibilityNodeInfo.ACTION_SET_TEXT: {
        CharSequence s = b == null ? null : b.getCharSequence(AccessibilityNodeInfo.ACTION_ARGUMENT_SET_TEXT_CHARSEQUENCE);
        return act(id, 5, 0, s == null ? "" : s.toString());
      }
    }
    if (action == android.R.id.accessibilityActionSetProgress && b != null)
      return act(id, 4, b.getFloat(AccessibilityNodeInfo.ACTION_ARGUMENT_PROGRESS_VALUE), null);
    return false;
  }

  @Override public AccessibilityNodeInfo findFocus(int what) {
    return what == AccessibilityNodeInfo.FOCUS_ACCESSIBILITY && reading >= 0 ? createAccessibilityNodeInfo(reading) : null;
  }

  private void send(int type, int id) {
    if (!manager.isEnabled() || view.getParent() == null) return;
    AccessibilityEvent e = AccessibilityEvent.obtain(type);
    e.setPackageName(view.getContext().getPackageName());
    if (id == 0) e.setSource(view);
    else {
      Node n = new Node();
      if (fill(id, n)) {
        e.setClassName(n.texts[3]);
        if (n.texts[0] != null) e.getText().add(n.texts[0]);
        e.setChecked((n.numbers[1] & CHECKED) != 0);
        e.setEnabled((n.numbers[1] & ENABLED) != 0);
      }
      e.setSource(view, id);
    }
    if (type == AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED) e.setContentChangeTypes(AccessibilityEvent.CONTENT_CHANGE_TYPE_SUBTREE);
    view.getParent().requestSendAccessibilityEvent(view, e);
  }

  // From NTK: 0 the keyboard is at another widget, 1 something looks different, 2 read this out
  void event(int what, int id) {
    send(what == 0 ? AccessibilityEvent.TYPE_VIEW_FOCUSED : what == 1 ? AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED
                   : AccessibilityEvent.TYPE_ANNOUNCEMENT, id);
  }

  boolean hover(MotionEvent e) {                 // "explore by touch"
    if (!manager.isEnabled() || !manager.isTouchExplorationEnabled()) return false;
    int now = e.getActionMasked() == MotionEvent.ACTION_HOVER_EXIT ? -1 : at(e.getX(), e.getY());
    if (now == under) return true;
    if (now > 0) send(AccessibilityEvent.TYPE_VIEW_HOVER_ENTER, now);
    if (under > 0) send(AccessibilityEvent.TYPE_VIEW_HOVER_EXIT, under);
    under = now;
    return true;
  }
}
