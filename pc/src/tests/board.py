"""Boot test. A local fixture exercises the optional browser with no external sites."""
import os
import sys
import shutil
import tempfile
import time
import subprocess
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'src' / 'bridge'))
from run import Bridge, machine

qemu = os.getenv('QEMU', 'qemu-system-i386')
browser = os.getenv('CHROMIUM')
base = ROOT/'build'
with tempfile.TemporaryDirectory() as folder:
    tmp = Path(folder)
    disk = tmp / 'test.img'
    shutil.copyfile(base/'YenData.img', disk)
    for mode in ('rom', 'disk', 'web'):
        if mode == 'web' and not browser:
            print('Set CHROMIUM to enable the additional browser test.')
            continue
        trace = tmp/'trace'
        trace.write_bytes(b'')
        dev = tmp/'page' if mode == 'web' else None
        b = Bridge(dev, browser) if dev else None
        cmd = machine(qemu, disk if mode != 'rom' else None, dev)
        cmd += ['-display','none','-monitor','stdio','-debugcon','file:'+str(trace)]
        guest = subprocess.Popen(cmd, stdin=subprocess.PIPE,stdout=subprocess.DEVNULL)
        def drive(t):
            until = time.monotonic() + t
            while time.monotonic() < until:
                if b: b.step()
                assert guest.poll() is None
                time.sleep(.015)
        def send(cmd,t=.18):
            guest.stdin.write((cmd+'\n').encode())
            guest.stdin.flush()
            drive(t)
        def image(name):
            file=base/(name+'.ppm')
            send('screendump '+str(file))
            raw=file.read_bytes()
            assert b'432 864' in raw[:35]
            return raw[-432*864*3:]
        def button():
            send('mouse_button 1', .075)
            send('mouse_button 0', .24)
        def wait_for(f):
            end=time.monotonic()+6
            while not f():
                drive(.05)
                if time.monotonic() > end:
                    raise TimeoutError(trace.read_bytes()[:100])
        try:
            wait_for(lambda: b'CORE / READY' in trace.read_bytes())
            drive(.25)
            if mode == 'rom':
                assert b'NO STORE' in trace.read_bytes()
                image('reset')
                send('sendkey f7')
                image('local')
                print('ROM only, no boot disk: OK')
            elif mode == 'disk':
                assert b'ATA / OK' in trace.read_bytes()
                for key in ('f1','s','i','d','f10'):
                    send('sendkey '+key)
                assert disk.read_bytes()[2049*512:2049*512+3]==b'SID'
                print('PS/2 keyboard and IDE persistence: OK')
            else:
                assert b.engine is None and b.get(2)==0
                send('sendkey f7')
                wait_for(lambda:b.seq>0)
                drive(.25)
                first=image('chromium')
                engine=b.engine
                def read(expr):
                    return engine.call('Runtime.evaluate',expression=expr)['result'].get('value')
                assert read('document.title')=='YenOS · Chromium'
                send('mouse_move -123 -46')
                button()
                print('event count',b.get(3),'title',read('document.title'),read('document.querySelector("h1").textContent'))
                assert read('document.body.classList.contains("day")')
                after=image('morning')
                # Compare actual Web pixels, independent of the moving cursor.
                assert first[228*432*3:240*432*3]!=after[228*432*3:240*432*3]
                send('mouse_move 0 105')
                send('mouse_move 0 105')
                button()
                for key in 'sid':send('sendkey '+key)
                print('field',read('document.querySelector("input").value'))
                image('typed')
                assert read('document.querySelector("input").value')=='sid'
                send('sendkey f4')
                assert b.get(2)==2 and engine.proc.poll() is None
                send('sendkey f7')
                assert b.engine is engine
                send('sendkey f9')
                wait_for(lambda:b.engine is None)
                assert engine.proc.poll() is not None and b.get(5)==0
                assert not any(b.mem[64:])
                send('sendkey f7')
                wait_for(lambda:b.seq>0)
                engine=b.engine
                assert not read('document.body.classList.contains("day")')
                send('sendkey f9')
                wait_for(lambda:b.engine is None)
                print('Chromium local page, pointer, JS, typing, hide, close, reopen: OK')
        finally:
            if guest.poll() is None:
                guest.stdin.write(b'quit\n')
                guest.stdin.flush()
            guest.wait(timeout=3)
            if b:b.close()
