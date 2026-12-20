package studio.sid.yen;
public class LinksTest {
  public static void main(String[] args) {
    if (!Links.address("example.org").equals("https://example.org"))
      throw new AssertionError();
    if (!Links.address("Yen OS").equals(
            "https://www.google.com/search?q=Yen+OS"))
      throw new AssertionError();
    String download = "https://example.org/release/v1.APK?channel=test#mobile";
    if (!Links.apk(download) || !Links.host(download).equals("example.org"))
      throw new AssertionError();
    if (Links.apk("https://example.org/docs?name=app.apk"))
      throw new AssertionError();
    for (String blocked :
         new String[] {"http://example.org/a.apk", "file:///tmp/demo.apk",
                       "javascript:alert(0)", "intent://test",
                       "https://someone@example.org/a.apk",
                       "content://demo.apk", "https://example.org:90000"})
      if (Links.host(blocked) != null || Links.address(blocked) != null)
        throw new AssertionError(blocked);
    String cleaned = Links.safeName("../../Documents/a.apk", true);
    if (cleaned.contains("/") || !cleaned.endsWith(".apk") ||
        cleaned.startsWith("."))
      throw new AssertionError();
    System.out.println("Browser input checks passed");
  }
}
