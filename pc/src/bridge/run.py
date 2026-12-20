#!/usr/bin/env python3
"""Launch YenOS in QEMU with an opt-in, Linux-hosted Chromium display device."""
import argparse
import mmap
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import time
import sys
from engine import Chromium, https

ROOT = Path(__file__).resolve().parents[2]
SIZE = 1 << 20


def machine(qemu, disk, device=None):
    args = [qemu, '-machine', 'pc,accel=tcg', '-cpu', '486', '-m', '16M',
            '-nodefaults', '-nic', 'none', '-no-reboot', '-name', 'YenOS 0.5',
            '-device', 'VGA,romfile=', '-bios', str(ROOT/'build'/'YenOS.rom')]
    if disk:
        args += ['-drive', 'file=' + str(disk).replace(',', ',,') + ',format=raw,if=ide,index=0']
    if device:
        args += ['-object', 'memory-backend-file,id=page,mem-path=' + str(device).replace(',', ',,') +
                 ',size=1M,share=on', '-device', 'ivshmem-plain,memdev=page']
    return args


class Bridge:
    def __init__(self, path, browser, online=False, url=None):
        self.browser, self.online, self.url = browser, online, url
        self.engine = None
        self.epoch = self.failed = None
        self.schedule = self.burst = 0
        self.seq = 0
        with path.open('x+b') as f:
            f.truncate(SIZE)
            self.mem = mmap.mmap(f.fileno(), SIZE)
        self.put(0, 0x59454e34)
        self.put(8, int(online))

    def get(self, i):
        return struct.unpack_from('<I', self.mem, i*4)[0]

    def put(self, i, n):
        struct.pack_into('<I', self.mem, i*4, n & 0xffffffff)

    def stop(self):
        self.put(5, 0)
        self.put(1, 0)
        if self.engine:
            self.engine.close()
            self.engine = None
        self.seq = 0
        self.epoch = None
        self.mem[64:320] = bytes(256)
        self.mem[512:800] = bytes(288)
        self.put(4, self.get(3))
        for pos in (4096, 4096 + (1 << 18)):
            self.mem[pos:pos+432*504] = bytes(432*504)

    def step(self):
        state, epoch = self.get(2), self.get(6)
        if self.engine and (not state or self.epoch != epoch):
            self.stop()
        if not state or self.failed == epoch:
            return
        if state != 1:
            self.schedule = 0
            return
        try:
            if not self.engine:
                self.put(4, self.get(3))
                self.put(5, 0)
                self.put(7, epoch)
                self.epoch = epoch
                self.engine = Chromium(self.browser, self.url, self.online, self.get(9) == 1)
                self.engine.cancel = lambda: self.get(2)==0 or self.get(6)!=self.epoch
                self.schedule = time.monotonic() + 0.08
                self.burst = self.schedule + 1
                return
            for _ in range(64):
                tail = self.get(4)
                if tail == self.get(3):
                    break
                event = self.get(16+(tail&63))
                self.put(4, tail+1)
                address = self.mem[512:640].split(b'\0',1)[0].decode('ascii','ignore')
                self.engine.event(event, address)
                self.burst = time.monotonic()+1
                self.schedule = min(self.schedule, time.monotonic()+0.035)
            if time.monotonic() < self.schedule:
                return
            result = self.engine.frame()
            self.schedule = time.monotonic() + (0.09 if time.monotonic()<self.burst else 0.6)
            if result and self.get(6)==epoch and self.get(2)==1:
                data, title = result
                self.seq = (self.seq+1)&0xffffffff or 1
                start = 4096 + ((self.seq&1)<<18)
                self.mem[start:start+len(data)] = data
                self.mem[768:800] = title.ljust(32,b'\0')
                self.put(5, 1)
                self.put(1, self.seq)
        except InterruptedError:
            self.stop()
        except Exception as e:
            self.stop()
            self.failed = epoch
            self.put(5, 2)
            print('Chromium unavailable:', type(e).__name__, str(e)[:160],file=sys.stderr)

    def close(self):
        self.stop()
        self.mem.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--online', action='store_true', help='Enable host browsing and the HTTPS address bar')
    parser.add_argument('--url', type=https, help='Initial HTTPS page if --online is enabled')
    parser.add_argument('--browser', default=shutil.which('chromium') or shutil.which('chromium-browser'))
    parser.add_argument('--qemu', default=shutil.which('qemu-system-i386') or shutil.which('qemu-system-x86_64'))
    args = parser.parse_args()
    if not (args.browser and args.qemu):
        parser.error("Install QEMU and Chromium or give paths using --qemu and --browser")
    if args.url and not args.online:
        parser.error("--url requires --online")
    if not sys.platform.startswith("linux"):
        parser.error("This optional display uses a Linux host")
    with tempfile.TemporaryDirectory(prefix="yen-pci-") as temp:
        page = Path(temp)/'bar2'
        driver = Bridge(page, args.browser, args.online, args.url)
        try:
            cmd = machine(args.qemu, ROOT/'build'/'YenData.img', page)
            with subprocess.Popen(cmd) as guest:
                try:
                    while guest.poll() is None:
                        driver.step()
                        time.sleep(.016)
                except KeyboardInterrupt:
                    pass
                finally:
                    if guest.poll() is None:
                        guest.terminate()
                    guest.wait(timeout=5)
        finally:
            driver.close()


if __name__ == '__main__':
    main()
