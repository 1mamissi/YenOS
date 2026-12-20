package studio.sid.yen;
import java.net.URI;
import java.net.URLEncoder;
import java.util.Locale;

// Only normal public HTTPS-style URLs are eligible for dispatch. Never
// forward intents, file paths, embedded credentials or data/blob payloads.
final class Links {
  static String host(String url) {
    try {
      URI u = new URI(url);
      String h = u.getHost();
      if (h == null || h.isEmpty() ||
          !"https".equalsIgnoreCase(u.getScheme()) ||
          u.getRawUserInfo() != null || u.getPort() > 65535 || u.getPort() == 0)
        return null;
      return h.toLowerCase(Locale.ROOT) +
          (u.getPort() > 0 ? ":" + u.getPort() : "");
    } catch (Exception e) {
      return null;
    }
  }
  static boolean apk(String url) {
    try {
      return new URI(url).getPath().toLowerCase(Locale.ROOT).endsWith(".apk");
    } catch (Exception e) {
      return false;
    }
  }
  static String address(String text) {
    String s = text.trim();
    if (s.isEmpty())
      return null;
    if (s.contains("://") || s.matches("(?i)^[a-z][a-z0-9+.-]*:[^0-9].*"))
      return host(s) == null ? null : s;
    if (!s.contains(" ") && s.contains("."))
      return host("https://" + s) == null ? null : "https://" + s;
    try {
      return "https://www.google.com/search?q=" + URLEncoder.encode(s, "UTF-8");
    } catch (Exception e) {
      return null;
    }
  }
  static String safeName(String candidate, boolean apk) {
    String n =
        candidate == null ? "" : candidate.replaceAll("[^a-zA-Z0-9_.-]", "_");
    n = n.replaceFirst("^[._-]+", "");
    if (n.isEmpty())
      n = "YenOS";
    if (n.length() > 72)
      n = n.substring(0, 72);
    if (apk && !n.toLowerCase(Locale.ROOT).endsWith(".apk"))
      n += ".apk";
    return n;
  }
}
