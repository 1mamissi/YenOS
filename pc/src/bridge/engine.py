"""A single disposable, headless Chromium instance. Private DevTools pipes only."""
import base64
import json
import os
from pathlib import Path
import select
import signal
import subprocess
import sys
import tempfile
import time
from urllib.parse import urlsplit
from pixels import pixels, W, H

HOME = "data:text/html;base64," + base64.b64encode(
    Path(__file__).with_name("home.html").read_bytes()).decode("ascii")

# Chromium expects command and response streams on file descriptors 3 and 4.
CHILD = """
import os,sys
a,b=map(int,sys.argv[1:3])
r,w=os.dup(a),os.dup(b)
os.dup2(r,3,inheritable=True)
os.dup2(w,4,inheritable=True)
for fd in (r,w,a,b):
    if fd>4: os.close(fd)
os.execv(sys.argv[3],sys.argv[3:])
"""


def https(text):
    if '://' not in text:
        text = 'https://' + text
    try:
        u = urlsplit(text)
        if (u.scheme == 'https' and u.hostname and not u.username and not u.password
                and '\\' not in text and len(text) < 2048):
            return text
    except ValueError:
        pass
    raise ValueError("Expected a valid HTTPS URL")


class Chromium:
    def __init__(self, executable, url=None, online=False, english=False):
        self.home = HOME
        if english:
            english_html = base64.b64decode(HOME.split(',',1)[1]).replace(b'zh-Hans',b'en')
            self.home = 'data:text/html;base64,'+base64.b64encode(english_html).decode()
        self.start = https(url) if online and url else self.home
        self.online = online
        self.cancel = None
        self.session = None
        self.buffer = bytearray()
        self.last = None
        self.number = 0
        self.profile = tempfile.TemporaryDirectory(prefix="yen-profile-")
        rd, self.write = os.pipe()
        self.read, wr = os.pipe()
        self.proc = None
        try:
            args = [executable, '--headless', '--disable-gpu', '--no-first-run',
                    '--no-default-browser-check', '--disable-sync', '--disable-extensions',
                    '--disable-background-networking', '--disable-component-update',
                    '--remote-debugging-pipe', '--user-data-dir=' + self.profile.name,
                    '--window-size=432,504', 'about:blank']
            self.proc = subprocess.Popen(
                [sys.executable, '-c', CHILD, str(rd), str(wr), *args],
                pass_fds=(rd, wr), start_new_session=True, stdin=subprocess.DEVNULL)
        finally:
            os.close(rd)
            os.close(wr)
        try:
            version = self.call('Browser.getVersion')['product']
            print('Chromium started', self.proc.pid, version, flush=True)
            self.call('Browser.setDownloadBehavior', behavior='deny')
            pages = self.call('Target.getTargets')['targetInfos']
            target = next((x['targetId'] for x in pages if x['type'] == 'page'), None)
            if not target:
                target = self.call('Target.createTarget', url='about:blank')['targetId']
            self.session = self.call('Target.attachToTarget', targetId=target,
                                     flatten=True)['sessionId']
            self.call('Emulation.setDeviceMetricsOverride', width=W, height=H,
                      deviceScaleFactor=1, mobile=False)
            self.call('Page.enable')
            self.call("Emulation.setFocusEmulationEnabled",enabled=True)
            if not online:
                self.call('Network.enable')
                self.call('Network.emulateNetworkConditions', offline=True, latency=0,
                          downloadThroughput=-1, uploadThroughput=-1)
            self.go(self.start)
        except BaseException:
            self.close()
            raise

    def call(self, method, **params):
        self.number += 1
        msg = dict(id=self.number, method=method, params=params)
        if self.session and not method.startswith(('Browser.', 'Target.')):
            msg['sessionId'] = self.session
        data = json.dumps(msg).encode() + b'\0'
        while data:
            data = data[os.write(self.write, data):]
        deadline = time.monotonic() + 8
        while True:
            cut = self.buffer.find(0)
            if cut < 0:
                left = deadline - time.monotonic()
                if self.cancel and self.cancel():
                    raise InterruptedError("Tab closed")
                if left <= 0:
                    raise TimeoutError(method)
                if not select.select([self.read], [], [], min(left,0.05))[0]:
                    continue
                chunk = os.read(self.read, 65536)
                if not chunk or len(self.buffer) > 8 * 1024 * 1024:
                    raise OSError("Chromium disconnected or oversized response")
                self.buffer.extend(chunk)
                continue
            reply = json.loads(self.buffer[:cut])
            del self.buffer[:cut+1]
            if reply.get('method') == 'Page.javascriptDialogOpening':
                # The prototype does not expose native dialog controls.
                self.number += 1
                os.write(self.write, json.dumps(dict(id=self.number, sessionId=self.session,
                    method='Page.handleJavaScriptDialog', params={'accept':False})).encode()+b'\0')
            if reply.get('id') != msg['id']:
                continue
            if 'error' in reply:
                raise RuntimeError(method + ' ' + str(reply['error']))
            return reply['result']

    def go(self, url):
        self.call('Page.navigate', url=url)
        self.last = None

    def event(self, e, address):
        if e >> 28 == 1:
            x, y = e & 1023, (e >> 10) & 1023
            if x >= W or y >= H:
                return
            for kind in ('mousePressed', 'mouseReleased'):
                self.call('Input.dispatchMouseEvent', type=kind, x=x, y=y, button='left', clickCount=1)
        elif e >> 28 == 2:
            c = e & 255
            if c in (8,10):
                key, code = ('Backspace',8) if c == 8 else ('Enter',13)
                for kind in ('keyDown','keyUp'):
                    self.call('Input.dispatchKeyEvent', type=kind, key=key, code=key,
                              windowsVirtualKeyCode=code, text='\r' if c==10 and kind=='keyDown' else '')
            elif 32 <= c < 127:
                self.call('Input.insertText', text=chr(c))
        elif e == 1:
            history = self.call('Page.getNavigationHistory')
            i = history['currentIndex']
            if i > 0 and history['entries'][i-1]['url'] != 'about:blank':
                self.call('Page.navigateToHistoryEntry', entryId=history['entries'][i-1]['id'])
            else:
                self.go(self.start)
        elif e == 2:
            self.go(self.start)
        elif e == 3:
            self.call('Page.reload')
        elif e in (4,5):
            self.call('Input.dispatchMouseEvent', type='mouseWheel', x=W//2, y=H//2,
                      deltaX=0, deltaY=345 if e==5 else -345)
        elif e == 6 and self.online:
            try:
                url = https(address)
            except ValueError:
                url = self.start
            self.go(url)

    def frame(self):
        png = self.call('Page.captureScreenshot', format='png', optimizeForSpeed=True)['data']
        url = self.call('Page.getFrameTree')['frameTree']['frame']['url']
        if url == self.home:
            title = 'CHROMIUM / ' + ('CLICK FOR URL' if self.online else 'LOCAL DEMO')
        elif url.startswith('https://'):
            host = urlsplit(url).hostname or ''
            title = 'HTTPS ' + (host if len(host)<=25 else '...'+host[-22:])
        else:
            title = 'CHROMIUM / CHECK URL'
        if self.last == (png, title):
            return None
        self.last = (png, title)
        return pixels(base64.b64decode(png)), title.encode('ascii', 'replace')[:31]

    def close(self):
        if self.proc:
            try:
                os.write(self.write, b'{"id":0,"method":"Browser.close"}\0')
            except OSError:
                pass
            try:
                self.proc.wait(timeout=1.5)
            except subprocess.TimeoutExpired:
                try:
                    os.killpg(self.proc.pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
                self.proc.wait()
            print('Chromium stopped', self.proc.pid, flush=True)
        os.close(self.read)
        os.close(self.write)
        self.profile.cleanup()
