//
// The app's one window on Android. NTK's windows are composed in its NtkView;
// main() runs in a thread of its own.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
package org.novatoolkit.ntk;

import android.app.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.content.res.Configuration;
import android.net.Uri;
import android.os.*;
import android.provider.OpenableColumns;
import android.database.Cursor;
import android.system.Os;
import android.view.*;
import java.io.*;
import java.util.ArrayList;
import java.util.HashMap;

public class NtkActivity extends Activity {
  static NtkActivity current;                    // null while there is none
  static NtkView view;                           // stays when Android makes the activity anew
  private static boolean started;
  private static ClipboardManager clipboard;
  private static final int OPEN = 7001, SAVE = 7002;

  // ------------------------------------------------------------------ what NTK is told (n_android_jni.cxx)
  static native void start(String files, String cache, String lib, String language, String[] args);
  static native void settings(boolean dark, float text, int accent, boolean contrast, boolean still);
  static native void back();
  static native void active(boolean on);
  static native void files(String[] paths);
  static native void note(int id, String action);

  @Override protected void onCreate(Bundle state) {
    super.onCreate(state);
    current = this;
    getWindow().requestFeature(Window.FEATURE_NO_TITLE);
    getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
    if (Build.VERSION.SDK_INT >= 30) getWindow().setDecorFitsSystemWindows(false);
    if (Build.VERSION.SDK_INT >= 28)
      getWindow().getAttributes().layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
    getWindow().setStatusBarColor(0);
    getWindow().setNavigationBarColor(0);
    clipboard = (ClipboardManager)getSystemService(CLIPBOARD_SERVICE);
    if (view == null) view = new NtkView(getApplicationContext());
    else if (view.getParent() != null) ((ViewGroup)view.getParent()).removeView(view);
    setContentView(view);
    if (Build.VERSION.SDK_INT >= 29) getWindow().setNavigationBarContrastEnforced(false);     // only now: it reads the theme before
    view.requestFocus();
    if (Build.VERSION.SDK_INT >= 33)
      getOnBackInvokedDispatcher().registerOnBackInvokedCallback(0, () -> back());
    if (!started) {
      started = true;
      String lib = "main";
      try {
        Bundle m = getPackageManager().getActivityInfo(getComponentName(), PackageManager.GET_META_DATA).metaData;
        if (m != null && m.getString("org.novatoolkit.lib") != null) lib = m.getString("org.novatoolkit.lib");
      } catch (PackageManager.NameNotFoundException e) { }
      System.loadLibrary(lib);
      unpack("fonts/IBMPlexSans.ttf");
      unpack("locale");
      environment();
      settings(getResources().getConfiguration());
      String args = extra("args");
      start(getFilesDir().getPath(), getCacheDir().getPath(), lib, getResources().getConfiguration().getLocales().toLanguageTags(),
            args == null || args.isEmpty() ? new String[0] : args.split(" "));
    } else settings(getResources().getConfiguration());
  }

  // For tests: am start ... --es env "NAME=value NAME=value". Only while the
  // app is debuggable: any other app could send that, too.
  private String extra(String name) {
    boolean debug = (getApplicationInfo().flags & android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE) != 0;
    return debug ? getIntent().getStringExtra(name) : null;
  }
  private void environment() {
    String env = extra("env");
    if (env != null) for (String e : env.split(" ")) {
      int i = e.indexOf('=');
      if (i > 0) try { Os.setenv(e.substring(0, i), e.substring(i + 1), true); } catch (Exception x) { }
    }
  }

  private void unpack(String name) {             // an asset, as a file that NTK can open
    File to = new File(getFilesDir(), "ntk/" + name);
    try {
      String[] inside = getAssets().list(name);
      if (inside != null && inside.length > 0) { for (String s : inside) unpack(name + "/" + s); return; }
      long when = getPackageManager().getPackageInfo(getPackageName(), 0).lastUpdateTime;
      if (to.exists() && to.lastModified() >= when) return;
      to.getParentFile().mkdirs();
      try (InputStream in = getAssets().open(name); OutputStream out = new FileOutputStream(to)) { copy(in, out); }
    } catch (Exception e) { }                    // it isn't there: fine
  }

  static void copy(InputStream in, OutputStream out) throws IOException {
    byte[] b = new byte[65536];
    for (int n; (n = in.read(b)) > 0; ) out.write(b, 0, n);
  }

  private void settings(Configuration c) {
    boolean dark = (c.uiMode & Configuration.UI_MODE_NIGHT_MASK) == Configuration.UI_MODE_NIGHT_YES;
    int accent = Build.VERSION.SDK_INT >= 31 ? getColor(android.R.color.system_accent1_600) & 0xffffff : -1;
    boolean contrast = false;
    if (Build.VERSION.SDK_INT >= 34) contrast = ((UiModeManager)getSystemService(UI_MODE_SERVICE)).getContrast() > 0.4f;
    boolean still = android.provider.Settings.Global.getFloat(getContentResolver(),
        android.provider.Settings.Global.ANIMATOR_DURATION_SCALE, 1) == 0;
    settings(dark, c.fontScale, accent, contrast, still);
  }

  @Override public void onConfigurationChanged(Configuration c) { super.onConfigurationChanged(c); settings(c); }
  @Override protected void onResume() { super.onResume(); current = this; settings(getResources().getConfiguration()); }
  @Override public void onWindowFocusChanged(boolean on) { super.onWindowFocusChanged(on); active(on); }
  @Override public void onBackPressed() { back(); }
  @Override protected void onDestroy() { if (current == this) current = null; super.onDestroy(); }

  // ------------------------------------------------------------------ what NTK asks for, from its thread

  private static void onUi(Runnable r) { new Handler(Looper.getMainLooper()).post(r); }

  static void finished(int code) {               // main() has returned
    onUi(() -> {
      if (current != null) current.finishAndRemoveTask();
      new Handler(Looper.getMainLooper()).postDelayed(() -> System.exit(code), 200);
    });
  }

  static boolean openUri(String uri) {
    NtkActivity a = current;
    if (a == null) return false;
    try { a.startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(uri)).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); return true; }
    catch (RuntimeException e) { return false; }
  }

  static void setClipboard(String text, String html) {
    try { clipboard.setPrimaryClip(html == null ? ClipData.newPlainText("", text) : ClipData.newHtmlText("", text, html)); }
    catch (RuntimeException e) { }
  }

  static String getClipboard(boolean html) {
    try {
      ClipData d = clipboard.getPrimaryClip();
      if (d == null || d.getItemCount() == 0) return null;
      if (html) return d.getItemAt(0).getHtmlText();
      CharSequence s = d.getItemAt(0).coerceToText(view.getContext());
      return s == null ? null : s.toString();
    } catch (RuntimeException e) { return null; }
  }

  // Dark or light signs on the system's bars
  static void bars(boolean dark) {
    onUi(() -> {
      if (current == null) return;
      if (Build.VERSION.SDK_INT >= 30) {
        int light = WindowInsetsController.APPEARANCE_LIGHT_STATUS_BARS | WindowInsetsController.APPEARANCE_LIGHT_NAVIGATION_BARS;
        current.getWindow().getInsetsController().setSystemBarsAppearance(dark ? 0 : light, light);
        return;
      }
      int both = View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR | View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR;
      View d = current.getWindow().getDecorView();
      d.setSystemUiVisibility(dark ? d.getSystemUiVisibility() & ~both : d.getSystemUiVisibility() | both);
    });
  }

  static void fullscreen(boolean on) {
    onUi(() -> {
      if (current == null) return;
      if (Build.VERSION.SDK_INT >= 30) {
        WindowInsetsController c = current.getWindow().getInsetsController();
        c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
        if (on) c.hide(WindowInsets.Type.systemBars()); else c.show(WindowInsets.Type.systemBars());
      } else {
        int all = View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY;
        View d = current.getWindow().getDecorView();
        d.setSystemUiVisibility(on ? d.getSystemUiVisibility() | all : d.getSystemUiVisibility() & ~all);
      }
    });
  }

  // ------------------------------------------------------------------ files

  // ".png" -> "image/png"
  private static String mime(String t) {
    if (!t.startsWith(".")) return t;
    String m = android.webkit.MimeTypeMap.getSingleton().getMimeTypeFromExtension(t.substring(1).toLowerCase());
    return m == null ? "*/*" : m;
  }

  static void pickFiles(String[] wanted, boolean many) {
    String[] types = new String[wanted.length];
    boolean any = false;
    for (int i = 0; i < types.length; i++) if ((types[i] = mime(wanted[i])).equals("*/*")) any = true;
    boolean all = any;
    onUi(() -> {
      if (current == null) { files(null); return; }
      Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
      i.addCategory(Intent.CATEGORY_OPENABLE);
      i.setType(types.length == 1 ? types[0] : "*/*");
      if (types.length > 1 && !all) i.putExtra(Intent.EXTRA_MIME_TYPES, types);
      i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, many);
      launch(i, OPEN);
    });
  }

  static void newFile(String name, String type) {
    onUi(() -> {
      if (current == null) { files(null); return; }
      Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
      i.addCategory(Intent.CATEGORY_OPENABLE);
      i.setType(mime(type));
      i.putExtra(Intent.EXTRA_TITLE, name);
      launch(i, SAVE);
    });
  }

  private static void launch(Intent i, int what) {
    try { current.startActivityForResult(i, what); } catch (RuntimeException e) { files(null); }
  }

  private static final HashMap<String, FileObserver> watched = new HashMap<>();

  @Override protected void onActivityResult(int what, int result, Intent data) {
    if (what != OPEN && what != SAVE) { super.onActivityResult(what, result, data); return; }
    if (result != RESULT_OK || data == null) { files(null); return; }
    ArrayList<Uri> uris = new ArrayList<>();
    if (data.getClipData() != null)
      for (int i = 0; i < data.getClipData().getItemCount(); i++) uris.add(data.getClipData().getItemAt(i).getUri());
    else if (data.getData() != null) uris.add(data.getData());
    Context app = getApplicationContext();
    new Thread(() -> {                           // the files may come from a network
      ArrayList<String> paths = new ArrayList<>();
      for (Uri u : uris) try { paths.add(what == OPEN ? fetch(app, u) : place(app, u)); } catch (Exception e) { }
      files(paths.isEmpty() ? null : paths.toArray(new String[0]));
    }).start();
  }

  private static File local(Context app, Uri u) {
    String name = null;
    try (Cursor c = app.getContentResolver().query(u, new String[] { OpenableColumns.DISPLAY_NAME }, null, null, null)) {
      if (c != null && c.moveToFirst()) name = c.getString(0);
    } catch (RuntimeException e) { }
    if (name == null) name = "file";
    name = name.replace('/', '_');
    if (name.startsWith(".")) name = "_" + name;
    File dir = new File(app.getCacheDir(), "documents/" + Integer.toHexString(u.toString().hashCode()));
    dir.mkdirs();
    return new File(dir, name);
  }

  // Apps want a path, Android gives a document: the app gets a copy of it.
  private static String fetch(Context app, Uri u) throws IOException {
    File f = local(app, u);
    try (InputStream in = app.getContentResolver().openInputStream(u); OutputStream out = new FileOutputStream(f)) { copy(in, out); }
    return f.getPath();
  }

  // The other way round: whenever the app has written the file, the document gets it.
  private static String place(Context app, Uri u) {
    File f = local(app, u);
    f.delete();
    FileObserver o = new FileObserver(f.getParent(), FileObserver.CLOSE_WRITE | FileObserver.MOVED_TO) {
      @Override public void onEvent(int event, String name) {
        if (!f.getName().equals(name)) return;
        try (InputStream in = new FileInputStream(f); OutputStream out = app.getContentResolver().openOutputStream(u, "rwt")) { copy(in, out); }
        catch (Exception e) { android.util.Log.e("ntk", "can't save " + u, e); }
      }
    };
    o.startWatching();
    synchronized (watched) { watched.put(f.getPath(), o); }
    return f.getPath();
  }

  // ------------------------------------------------------------------ notifications

  private static final String CHANNEL = "ntk";

  static boolean mayNotify() {
    return ((NotificationManager)view.getContext().getSystemService(NOTIFICATION_SERVICE)).areNotificationsEnabled();
  }

  static void notify(int id, String title, String body, String[] buttons, int urgency) {
    onUi(() -> {
      Context app = view.getContext();
      NotificationManager m = (NotificationManager)app.getSystemService(NOTIFICATION_SERVICE);
      if (Build.VERSION.SDK_INT >= 33 && current != null &&
          app.checkSelfPermission("android.permission.POST_NOTIFICATIONS") != PackageManager.PERMISSION_GRANTED)
        current.requestPermissions(new String[] { "android.permission.POST_NOTIFICATIONS" }, 1);
      String channel = CHANNEL + urgency;
      m.createNotificationChannel(new NotificationChannel(channel, app.getApplicationInfo().loadLabel(app.getPackageManager()),
          urgency == 0 ? NotificationManager.IMPORTANCE_LOW : urgency == 2 ? NotificationManager.IMPORTANCE_HIGH : NotificationManager.IMPORTANCE_DEFAULT));
      Notification.Builder b = new Notification.Builder(app, channel).setContentTitle(title).setContentText(body)
          .setStyle(new Notification.BigTextStyle().bigText(body)).setAutoCancel(true)
          .setSmallIcon(android.R.drawable.ic_dialog_info).setContentIntent(answer(app, id, "default", 0));
      for (int i = 0; i < buttons.length; i++)
        b.addAction(new Notification.Action.Builder(null, buttons[i], answer(app, id, buttons[i], i + 1)).build());
      m.notify(id, b.build());
    });
  }

  private static PendingIntent answer(Context app, int id, String action, int n) {
    Intent i = app.getPackageManager().getLaunchIntentForPackage(app.getPackageName());
    i.addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP).putExtra("ntk.note", id).putExtra("ntk.action", action);
    return PendingIntent.getActivity(app, id * 16 + n, i, PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);
  }

  @Override protected void onNewIntent(Intent i) {
    super.onNewIntent(i);
    int id = i.getIntExtra("ntk.note", 0);
    if (id == 0) return;
    cancelNote(id);
    note(id, i.getStringExtra("ntk.action"));
  }

  static void cancelNote(int id) {
    ((NotificationManager)view.getContext().getSystemService(NOTIFICATION_SERVICE)).cancel(id);
  }
}
