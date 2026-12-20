package studio.sid.yen;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.*;
import android.net.Uri;
import android.os.*;
import android.provider.OpenableColumns;
import android.util.AtomicFile;
import android.view.*;
import android.view.inputmethod.InputMethodManager;
import android.widget.*;
import java.io.*;
import java.util.Calendar;
import java.util.Locale;
import java.util.TimeZone;

public final class Main extends Activity {
  static { System.loadLibrary("yen"); }
  static native void reset();
  static native int frame(Bitmap page, int event, int ticks, int date,
                          int clock);
  static native int word(int index, int write, int value);
  static native void letter(int pos, int ascii);
  static native int scalar(int index);
  static native void glyphRow(int index, int row, int first, int last);
  private void prepareFont() {
    Paint brush = new Paint(Paint.ANTI_ALIAS_FLAG);
    brush.setTextLocale(Locale.SIMPLIFIED_CHINESE);
    brush.setTextSize(22f);
    brush.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
    brush.setTextAlign(Paint.Align.CENTER);
    brush.setColor(Color.WHITE);
    if (!brush.hasGlyph("中"))
      return;
    final Bitmap tile = Bitmap.createBitmap(24, 24, Bitmap.Config.ARGB_8888);
    final Canvas canvas = new Canvas(tile);
    int[] rgba = new int[24 * 24];
    Rect r = new Rect();
    for (int i = 0; scalar(i) != 0; i++) {
      String s = String.valueOf((char)scalar(i));
      if (!brush.hasGlyph(s))
        break;
      tile.eraseColor(Color.TRANSPARENT);
      brush.getTextBounds(s, 0, 1, r);
      canvas.drawText(s, 12f, Math.round(12f - r.exactCenterY()), brush);
      tile.getPixels(rgba, 0, 24, 0, 0, 24, 24);
      for (int y = 0; y < 24; y++) {
        int lo = 0, hi = 0;
        for (int x = 0; x < 12; x++) {
          lo |= (((rgba[y * 24 + x] >>> 24) + 42) / 85) << (x * 2);
          hi |= (((rgba[y * 24 + x + 12] >>> 24) + 42) / 85) << (x * 2);
        }
        glyphRow(i, y, lo, hi);
      }
    }
    tile.recycle();
  }
  boolean english() { return (bits & 128) != 0; }
  String tr(String cn, String en) { return english() ? en : cn; }
  private final Calendar calendar = Calendar.getInstance();
  private final long start = SystemClock.elapsedRealtime();
  private final Bitmap page =
      Bitmap.createBitmap(432, 864, Bitmap.Config.RGB_565);
  private final Rect viewport = new Rect();
  private final Runnable wake = () -> dispatch(0);
  private AtomicFile save;
  private FrameLayout scene;
  private Display display;
  private WebPane web;
  private boolean running;
  private boolean stopped;
  private int bits;
  private static final int PICK = 12;

  @Override
  public void onCreate(Bundle b) {
    super.onCreate(b);
    getWindow().setStatusBarColor(0xff101326);
    getWindow().setNavigationBarColor(0xff0c0e20);
    save = new AtomicFile(new File(getFilesDir(), "yen02.store"));
    reset();
    load();
    prepareFont();
    scene = new FrameLayout(this);
    scene.setBackgroundColor(0xff101326);
    display = new Display();
    scene.addView(display, new FrameLayout.LayoutParams(-1, -1));
    setContentView(scene);
  }

  private final class Display extends View {
    final Paint paint = new Paint();
    Display() {
      super(Main.this);
      paint.setFilterBitmap(false);
      setFocusableInTouchMode(true);
      setContentDescription("YenOS");
    }
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
      int width = Math.min(w, h / 2), left = (w - width) / 2,
          top = (h - 2 * width) / 2;
      viewport.set(left, top, left + width, top + 2 * width);
      if (web != null)
        post(() -> layoutWeb());
    }
    protected void onDraw(Canvas c) {
      c.drawBitmap(page, null, viewport, paint);
    }
    public boolean onTouchEvent(MotionEvent e) {
      int x = (int)e.getX(), y = (int)e.getY();
      if (e.getActionMasked() == MotionEvent.ACTION_UP &&
          viewport.contains(x, y)) {
        dispatch(0x80000000 |
                 ((y - viewport.top) * 864 / viewport.height() << 16) |
                 ((x - viewport.left) * 432 / viewport.width()));
      }
      return true;
    }
  }

  private void layoutWeb() {
    if (web == null || viewport.isEmpty())
      return;
    FrameLayout.LayoutParams p = new FrameLayout.LayoutParams(
        viewport.width(), viewport.height() * 630 / 864);
    p.leftMargin = viewport.left;
    p.topMargin = viewport.top + viewport.height() * 168 / 864;
    // Keep a useful address bar even with a large soft keyboard.
    if (viewport.width() < scene.getWidth() * 3 / 4) {
      p.width = scene.getWidth();
      p.leftMargin = 0;
    }
    web.setLayoutParams(p);
  }
  void hideKeys() {
    ((InputMethodManager)getSystemService(INPUT_METHOD_SERVICE))
        .hideSoftInputFromWindow(scene.getWindowToken(), 0);
    display.requestFocus();
  }
  private void releaseWeb() {
    if (web == null)
      return;
    hideKeys();
    scene.removeView(web);
    web.release();
    web = null;
  }
  private void webState() {
    if ((bits & 64) == 0) {
      releaseWeb();
      return;
    }
    boolean front = (bits & 32) != 0;
    if (web == null && front) {
      web = new WebPane(this);
      scene.addView(web);
      layoutWeb();
    }
    if (web != null) {
      if (!front && web.isShown())
        hideKeys();
      web.setVisibility(front ? View.VISIBLE : View.GONE);
      web.active(front && running);
    }
  }
  private void dispatch(int ev) {
    if (stopped)
      return;
    display.removeCallbacks(wake);
    long wall = System.currentTimeMillis();
    calendar.setTimeInMillis(wall);
    int date = (calendar.get(Calendar.YEAR) % 100) * 10000 +
               (calendar.get(Calendar.MONTH) + 1) * 100 +
               calendar.get(Calendar.DAY_OF_MONTH);
    int hour = calendar.get(Calendar.HOUR_OF_DAY) * 100 +
               calendar.get(Calendar.MINUTE);
    int old = bits;
    bits = frame(page, ev, (int)((SystemClock.elapsedRealtime() - start) / 10),
                 date, hour);
    if (bits < 0) {
      stopped = true;
      new AlertDialog.Builder(this)
          .setTitle("YenOS 已暂停")
          .setMessage("错误 " + Integer.toHexString(-bits))
          .setPositiveButton("关闭", (d, i) -> finish())
          .show();
      return;
    }
    if ((bits & 1) != 0)
      display.invalidate();
    if ((bits & 2) != 0)
      persist();
    if (((bits ^ old) & 128) != 0 && web != null)
      web.translate();
    if (((bits ^ old) & 96) != 0 || web == null && (bits & 32) != 0)
      webState();
    if ((bits & 16) != 0)
      pick();
    if (running) {
      int rate = (bits >> 2) & 3;
      display.postDelayed(wake, rate == 1   ? 100
                                : rate == 2 ? 1000
                                            : 60030 - wall % 60000);
    }
  }
  @Override
  protected void onResume() {
    super.onResume();
    running = true;
    calendar.setTimeZone(TimeZone.getDefault());
    dispatch(0);
    webState();
  }
  @Override
  protected void onPause() {
    running = false;
    display.removeCallbacks(wake);
    if (web != null)
      web.active(false);
    super.onPause();
  }
  @Override
  public void onTrimMemory(int level) {
    super.onTrimMemory(level);
    if (web != null && (!running || (bits & 32) == 0) &&
        level >= TRIM_MEMORY_RUNNING_LOW)
      web.trim();
  }
  @Override
  protected void onDestroy() {
    stopped = true;
    display.removeCallbacks(wake);
    releaseWeb();
    super.onDestroy();
  }
  @Override
  public void onBackPressed() {
    if ((bits & 32) != 0 && web != null && web.back())
      return;
    dispatch(27);
  }
  @Override
  public boolean onKeyDown(int key, KeyEvent e) {
    if ((bits & 32) != 0 || e.isAltPressed() || e.isCtrlPressed())
      return super.onKeyDown(key, e);
    int k = e.getUnicodeChar();
    if (key == KeyEvent.KEYCODE_ENTER)
      k = 10;
    if (key == KeyEvent.KEYCODE_DEL)
      k = 8;
    if (key == KeyEvent.KEYCODE_ESCAPE)
      k = 27;
    if (key == KeyEvent.KEYCODE_TAB)
      k = 9;
    if (k > 0 && k < 127) {
      dispatch(k);
      return true;
    }
    return super.onKeyDown(key, e);
  }
  void message(String s) { Toast.makeText(this, s, Toast.LENGTH_LONG).show(); }
  private void load() {
    try (DataInputStream f = new DataInputStream(
             new BufferedInputStream(save.openRead(), 2600))) {
      if (f.readInt() != 0x59454e32)
        throw new IOException();
      for (int i = 0; i < 640; i++)
        word(i, 1, f.readInt());
    } catch (FileNotFoundException empty) {
    } catch (IOException e) {
      reset();
      message(tr("无法读取存档", "Could not load saved data."));
    }
  }
  private void persist() {
    FileOutputStream out = null;
    try {
      out = save.startWrite();
      DataOutputStream f =
          new DataOutputStream(new BufferedOutputStream(out, 2600));
      f.writeInt(0x59454e32);
      for (int i = 0; i < 640; i++)
        f.writeInt(word(i, 0, 0));
      f.flush();
      save.finishWrite(out);
    } catch (IOException e) {
      save.failWrite(out);
      message(tr("手机写入失败，本次修改未保存到手机。",
                 "Could not save changes on this device."));
    }
  }
  private void pick() {
    Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT)
                   .addCategory(Intent.CATEGORY_OPENABLE)
                   .setType("*/*");
    try {
      startActivityForResult(i, PICK);
    } catch (RuntimeException e) {
      message(tr("找不到文件选择器", "No document picker is available."));
    }
  }
  @Override
  protected void onActivityResult(int request, int result, Intent data) {
    super.onActivityResult(request, result, data);
    if (request != PICK || result != RESULT_OK || data == null ||
        data.getData() == null)
      return;
    final Uri uri = data.getData();
    if (!"content".equals(uri.getScheme())) {
      message(tr("请选择文档中的文件", "Please select a document."));
      return;
    }
    new Thread(() -> {
      try {
        String name = "";
        try (Cursor c = getContentResolver().query(
                 uri, new String[] {OpenableColumns.DISPLAY_NAME}, null, null,
                 null)) {
          if (c != null && c.moveToFirst())
            name = c.getString(0).toLowerCase(Locale.ROOT);
        }
        if (!name.endsWith(".ypk") && !name.endsWith(".ysh"))
          throw new IOException();
        StringBuilder buf = new StringBuilder();
        try (InputStream in = new BufferedInputStream(
                 getContentResolver().openInputStream(uri), 1024)) {
          int ch, raw = 0;
          while ((ch = in.read()) != -1) {
            if (++raw > 880)
              throw new IOException();
            if (ch == 13)
              continue;
            if ((ch != 10 && (ch < 32 || ch > 126)) || buf.length() == 440)
              throw new IOException();
            buf.append((char)(ch >= 97 && ch <= 122 ? ch - 32 : ch));
          }
        }
        if (buf.length() == 0)
          throw new IOException();
        runOnUiThread(() -> {
          if (stopped)
            return;
          for (int n = 0; n < buf.length(); n++)
            letter(n, buf.charAt(n));
          letter(buf.length(), 0);
          dispatch(140);
        });
      } catch (Exception ex) {
        runOnUiThread(
            ()
                -> message(
                    tr("请选 .ypk 或 .ysh 纯文本文件，限 440 个英文字符。",
                       "Select a plain-text .ypk or .ysh file up to 440 " +
                       "ASCII characters.")));
      }
    }, "Yen import").start();
  }
}
