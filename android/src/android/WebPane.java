package studio.sid.yen;

import android.annotation.SuppressLint;
import android.app.AlertDialog;
import android.app.DownloadManager;
import android.content.*;
import android.graphics.Bitmap;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Environment;
import android.text.*;
import android.view.*;
import android.view.inputmethod.EditorInfo;
import android.webkit.*;
import android.widget.*;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.Locale;

final class WebPane extends LinearLayout {
  private static final int NIGHT = 0xff11152c, CARD = 0xff202541,
                           MINT = 0xff80f4d4, WHITE = 0xfffff9ef,
                           DIM = 0xffb1b8d4;
  private static final String TYPE = "application/vnd.android.package-archive";
  private final Main host;
  private final EditText address;
  private final FrameLayout body;
  private final ProgressBar progress;
  private final ScrollView home;
  private WebView page;
  private AlertDialog pending;
  private boolean front;
  private TextView heading, subheading, hint, find, history, demo;
  void translate() {
    heading.setText(host.tr("安卓 WebView", "Android WebView"));
    subheading.setText(host.tr("网页和 APK 下载", "Web and APK downloads"));
    hint.setText(
        host.tr("输入网址、关键词或 APK "
                    + "直链。\n下载前先确认来源，文件保存在手机的下载目录。",
                "Enter a URL, search term or APK link. Check the source "
                    + "before downloading. Files are saved in Downloads."));
    demo.setText(host.tr("试试离线网页", "Try the offline page"));
    find.setText(host.tr("打开 Google", "Open Google"));
    history.setText(host.tr("查看下载", "Downloads"));
    address.setHint(host.tr("搜索或输入 HTTPS 网址", "Search or enter a URL"));
  }
  private String location = "";
  private int px(int dp) {
    return Math.round(dp * getResources().getDisplayMetrics().density);
  }
  private GradientDrawable tile(int color, int radius) {
    GradientDrawable d = new GradientDrawable();
    d.setCornerRadius(px(radius));
    d.setColor(color);
    return d;
  }
  private TextView label(String text, int sp, int color) {
    TextView v = new TextView(host);
    v.setText(text);
    v.setTextSize(sp);
    v.setTextColor(color);
    v.setGravity(Gravity.CENTER);
    v.setIncludeFontPadding(false);
    return v;
  }
  private TextView action(String text, String hint,
                          View.OnClickListener click) {
    TextView b = label(text, 19, MINT);
    b.setContentDescription(hint);
    b.setOnClickListener(click);
    b.setFocusable(true);
    return b;
  }
  WebPane(Main main) {
    super(main);
    host = main;
    setOrientation(VERTICAL);
    setBackgroundColor(NIGHT);
    LinearLayout bar = new LinearLayout(host);
    bar.setGravity(Gravity.CENTER_VERTICAL);
    bar.addView(action("‹", host.tr("后退", "Back"), v -> {
                  if (!back())
                    host.message(host.tr("已在浏览器首页",
                                         "Already on the browser home page"));
                }), px(38), px(46));
    address = new EditText(host);
    address.setBackground(tile(CARD, 14));
    address.setSingleLine(true);
    address.setInputType(InputType.TYPE_CLASS_TEXT |
                         InputType.TYPE_TEXT_VARIATION_URI |
                         InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);

    address.setTextSize(14);
    address.setTextColor(WHITE);
    address.setHintTextColor(DIM);
    address.setPadding(px(12), 0, px(8), 0);
    address.setSelectAllOnFocus(true);
    address.setImeOptions(EditorInfo.IME_ACTION_GO |
                          EditorInfo.IME_FLAG_NO_EXTRACT_UI);
    address.setOnEditorActionListener((v, id, e) -> {
      if (id == EditorInfo.IME_ACTION_GO ||
          (e != null && e.getKeyCode() == KeyEvent.KEYCODE_ENTER &&
           e.getAction() == KeyEvent.ACTION_DOWN)) {
        go();
        return true;
      }
      return false;
    });
    bar.addView(address, new LayoutParams(0, px(44), 1));
    bar.addView(action("→", host.tr("前往", "Go"), v -> go()), px(40), px(46));
    bar.addView(action("↓", host.tr("手机的下载目录", "Phone downloads"),
                       v -> downloads()),
                px(39), px(46));
    addView(bar, -1, px(55));
    progress =
        new ProgressBar(host, null, android.R.attr.progressBarStyleHorizontal);
    progress.setMax(100);
    progress.setVisibility(INVISIBLE);
    addView(progress, -1, px(2));
    body = new FrameLayout(host);
    addView(body, new LayoutParams(-1, 0, 1));
    home = new ScrollView(host);
    LinearLayout intro = new LinearLayout(host);
    intro.setOrientation(VERTICAL);
    intro.setPadding(px(18), px(29), px(18), px(24));
    intro.setGravity(Gravity.CENTER_HORIZONTAL);
    TextView title = heading = label("", 28, WHITE);
    title.setTypeface(android.graphics.Typeface.MONOSPACE,
                      android.graphics.Typeface.BOLD);
    intro.addView(title, -1, px(58));
    intro.addView(subheading = label("", 16, MINT), -1, px(37));
    TextView tip = hint = label("", 14, DIM);
    tip.setLineSpacing(px(5), 1);
    tip.setPadding(0, px(16), 0, px(24));
    intro.addView(tip, -1, -2);
    demo = label("", 16, NIGHT);
    demo.setBackground(tile(MINT, 14));
    demo.setOnClickListener(v -> showDemo());
    intro.addView(demo, -1, px(48));
    TextView search = find = label("", 16, MINT);
    search.setOnClickListener(v -> navigate("https://www.google.com/"));
    intro.addView(search, -1, px(48));
    TextView downloads = history = label("", 15, WHITE);
    downloads.setOnClickListener(v -> downloads());
    intro.addView(downloads, -1, px(44));
    translate();
    home.addView(intro);
    body.addView(home, -1, -1);
  }
  private void showDemo() {
    if (!front)
      return;
    host.hideKeys();
    address.clearFocus();
    try (InputStream in = host.getAssets().open("demo.html")) {
      ByteArrayOutputStream bytes = new ByteArrayOutputStream();
      byte[] tmp = new byte[2048];
      int n;
      while ((n = in.read(tmp)) > 0)
        bytes.write(tmp, 0, n);
      String html = new String(bytes.toByteArray(), StandardCharsets.UTF_8)
                        .replace("zh-Hans", host.tr("zh-Hans", "en"))
                        .replace("data-engine=\"Chromium\"",
                                 "data-engine=\"Android WebView\"");
      if (!ensurePage())
        return;
      location = "yen://demo";
      showLocation();
      home.setVisibility(GONE);
      page.setVisibility(VISIBLE);
      page.loadDataWithBaseURL(null, html, "text/html", "UTF-8", null);
    } catch (IOException ex) {
      host.message(host.tr("无法读取离线网页", "Offline page unavailable."));
    }
  }
  private void downloads() {
    try {
      host.startActivity(new Intent(DownloadManager.ACTION_VIEW_DOWNLOADS));
    } catch (RuntimeException e) {
      host.message(host.tr("请从手机文件管理打开 Download 目录",
                           "Open Downloads in your file manager."));
    }
  }
  private void go() {
    if ("yen://demo".equals(address.getText().toString().trim())) {
      showDemo();
      return;
    }
    String link = Links.address(address.getText().toString());
    if (link == null) {
      host.message(host.tr("请输入关键词或有效的 HTTPS 地址",
                           "Enter a search term or an HTTPS address."));
      return;
    }
    navigate(link);
  }
  private void navigate(String url) {
    if (!front)
      return;
    host.hideKeys();
    address.clearFocus();
    if (Links.host(url) == null) {
      host.message(
          host.tr("仅支持 HTTPS 网址", "Only HTTPS URLs are supported."));
      return;
    }
    if (Links.apk(url)) {
      confirm(url, "", TYPE, -1);
      return;
    }
    if (!ensurePage())
      return;
    if (page.getVisibility() == VISIBLE && url.equals(page.getUrl())) {
      showLocation();
      page.reload();
      return;
    }
    location = url;
    showLocation();
    home.setVisibility(GONE);
    page.setVisibility(VISIBLE);
    page.loadUrl(url);
  }
  private void showLocation() {
    if (!address.isFocused()) {
      address.setText(location);
      address.setSelection(0);
    }
  }
  @SuppressLint("SetJavaScriptEnabled")
  private boolean ensurePage() {
    if (page != null)
      return true;
    try {
      page = new WebView(host);
      WebSettings s = page.getSettings();
      s.setAllowFileAccess(false);
      s.setAllowContentAccess(false);
      s.setAllowFileAccessFromFileURLs(false);
      s.setAllowUniversalAccessFromFileURLs(false);
      s.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
      s.setSafeBrowsingEnabled(true);
      s.setDomStorageEnabled(true);
      s.setJavaScriptEnabled(true);
      s.setJavaScriptCanOpenWindowsAutomatically(false);
      s.setSupportMultipleWindows(false);
      s.setBuiltInZoomControls(true);
      s.setDisplayZoomControls(false);
      s.setLoadWithOverviewMode(true);
      s.setUseWideViewPort(true);
      s.setMediaPlaybackRequiresUserGesture(true);
      CookieManager.getInstance().setAcceptThirdPartyCookies(page, false);
      page.setWebViewClient(new WebViewClient() {
        @Override
        public boolean shouldOverrideUrlLoading(WebView v,
                                                WebResourceRequest req) {
          String url = req.getUrl().toString();
          if (Links.host(url) == null) {
            if (front && req.isForMainFrame())
              host.message(host.tr("已拦截非 HTTPS 跳转",
                                   "Blocked a non-HTTPS redirect."));
            return true;
          }
          if (req.isForMainFrame() && Links.apk(url)) {
            confirm(url, "", TYPE, -1);
            return true;
          }
          return false;
        }
        @Override
        public void onPageStarted(WebView v, String url, Bitmap icon) {
          if (v != page)
            return;
          if ("about:blank".equals(url)) {
            location = "yen://demo";
            showLocation();
          } else if (Links.host(url) != null) {
            location = url;
            showLocation();
          }
        }
        @Override
        public void doUpdateVisitedHistory(WebView v, String url,
                                           boolean reload) {
          if (v == page && Links.host(url) != null) {
            location = url;
            showLocation();
          }
        }
        @Override
        public void onReceivedError(WebView v, WebResourceRequest request,
                                    WebResourceError e) {
          if (v == page && request.isForMainFrame() && front)
            host.message(host.tr("页面加载失败，请检查网址和网络",
                                 "Check the URL and your connection."));
        }
        @Override
        public boolean onRenderProcessGone(WebView v,
                                           RenderProcessGoneDetail detail) {
          if (v == page) {
            body.removeView(v);
            page = null;
            v.destroy();
            showHome(false);
            host.message(host.tr("网页已释放，可重新前往",
                                 "Page released. Tap Go to reload it."));
          }
          return true;
        }
      });
      page.setWebChromeClient(new WebChromeClient() {
        @Override
        public void onProgressChanged(WebView v, int n) {
          if (v != page)
            return;
          progress.setProgress(n);
          progress.setVisibility(n >= 100 ? INVISIBLE : VISIBLE);
        }
        @Override
        public void onPermissionRequest(PermissionRequest request) {
          request.deny();
        }
      });
      page.setDownloadListener(
          (url, ua, cd, type, length) -> confirm(url, cd, type, length));
      body.addView(page, -1, -1);
      return true;
    } catch (RuntimeException ex) {
      release();
      host.message(host.tr("无法启动 Android System WebView",
                           "Could not start Android System WebView."));
      return false;
    }
  }
  private void confirm(String url, String cd, String type, long bytes) {
    if (!front || pending != null || host.isFinishing())
      return;
    String origin = Links.host(url);
    if (origin == null) {
      host.message(host.tr("只支持 HTTPS 下载直链",
                           "Only direct HTTPS download links are supported."));
      return;
    }
    String guess;
    try {
      guess = URLUtil.guessFileName(url, cd, type);
    } catch (RuntimeException e) {
      guess = "YenOS";
    }
    boolean apk = Links.apk(url) || TYPE.equalsIgnoreCase(type) ||
                  guess.toLowerCase(Locale.ROOT).endsWith(".apk");
    String name = Links.safeName(guess, apk);
    String title = apk ? host.tr("下载 APK 到手机？", "Download APK to phone?")
                       : host.tr("下载文件到手机？", "Download file to phone?");
    String length =
        bytes > 0
            ? "  ·  " +
                  android.text.format.Formatter.formatFileSize(host, bytes)
            : "";
    pending =
        new AlertDialog.Builder(host)
            .setTitle(title)
            .setMessage(
                host.tr("请求来源\n", "Requested from\n") + origin + "\n\n" +
                name + length +
                host.tr("\n\n交给安卓下载管理器，关掉标签后仍会继续。文"
                            + "件存到手机的 Download 目录，不自动安装。",
                        "\n\nAndroid will continue the download after "
                            + "you close this tab. The file goes to "
                            + "Downloads and will not install automatically."))
            .setNegativeButton(host.tr("取消", "Cancel"), null)
            .setPositiveButton(host.tr("下载", "Download"),
                               (d, i) -> enqueue(url, name, apk))
            .create();
    pending.setOnDismissListener(d -> pending = null);
    pending.show();
  }
  private void enqueue(String url, String name, boolean apk) {
    try {
      DownloadManager.Request request =
          new DownloadManager.Request(Uri.parse(url));
      request.setTitle(name).setNotificationVisibility(
          DownloadManager.Request.VISIBILITY_VISIBLE_NOTIFY_COMPLETED);
      if (apk)
        request.setMimeType(TYPE);
      request.setDestinationInExternalPublicDir(Environment.DIRECTORY_DOWNLOADS,
                                                System.currentTimeMillis() +
                                                    "-" + name);
      ((DownloadManager)host.getSystemService(Context.DOWNLOAD_SERVICE))
          .enqueue(request);
      host.message(
          host.tr("已提交下载，点右侧 ↓ 查看进度",
                  "Download submitted. Tap the down arrow for progress."));
    } catch (RuntimeException e) {
      host.message(host.tr("无法提交下载，请检查系统下载管理器",
                           "Please check Android Download Manager."));
    }
  }
  private void showHome(boolean clear) {
    if (clear)
      location = "";
    home.setVisibility(VISIBLE);
    progress.setVisibility(INVISIBLE);
    showLocation();
  }
  boolean back() {
    if (address.hasFocus()) {
      host.hideKeys();
      address.clearFocus();
      showLocation();
      return true;
    }
    if (page == null)
      return false;
    if (page.canGoBack())
      page.goBack();
    else {
      release();
      showHome(true);
    }
    return true;
  }
  void active(boolean value) {
    if (front == value)
      return;
    front = value;
    if (page != null) {
      if (value) {
        page.resumeTimers();
        page.onResume();
      } else {
        page.onPause();
        page.pauseTimers();
      }
    }
  }
  void trim() {
    if (!front && page != null) {
      release();
      showHome(false);
    }
  }
  void release() {
    if (pending != null)
      pending.dismiss();
    if (page != null) {
      WebView old = page;
      page = null;
      if (!front)
        old.resumeTimers();
      old.stopLoading();
      body.removeView(old);
      old.setDownloadListener(null);
      old.setWebChromeClient(null);
      old.setWebViewClient(null);
      old.destroy();
    }
  }
}
