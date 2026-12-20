from ctypes import CDLL,c_void_p,string_at,memmove
from pathlib import Path
from subprocess import check_output
import sys
root=Path(__file__).resolve().parents[2]
vm=CDLL(str(root/'build/check.so'))
vm.peekmem.restype=vm.inbox.restype=vm.saved.restype=c_void_p
symbols={s.split()[2]:int(s.split()[0],16) for s in check_output(['nm',root/'build/yen.elf']).decode().splitlines() if len(s.split())==3}
def read(s,delta=0):return vm.peek(symbols[s]+delta)
ram=vm.peekmem()-0x7000
def local(app):return ram+symbols['arena']+read('offset',4*app)
def term():return string_at(local(4)+28)
def step(e):
    bits=vm.advance(e,105,261220,1245)
    assert bits>=0,(e,hex(-bits))
    return bits
def tap(x,y):return step(0x80000000|(y<<16)|x)
def typein(s):
    for c in s:step(ord(c))
def load(f):
    data=(root/'src/examples'/f).read_bytes()+b'\0'
    memmove(vm.inbox(),data,len(data));step(140)
def pic(n):
    if '--png' not in sys.argv:return
    from PIL import Image
    vm.screen.restype=c_void_p
    Image.frombytes('RGBA',(432,864),string_at(vm.screen(),432*864*4)).save(n+'.png')
def blank():
    while read('count'):tap(92 if read('count')>6 else 120,80)
    assert read('used')==0
    assert not any(string_at(ram+symbols['arena'],1824))
assert step(0)==1
assert read('mounted')==1
pic('home2')
assert not read('english')
tap(345,694)
pic('zhpref')
assert tap(332,311)&128 and read('english')
assert tap(332,418)&128 and read('theme')
assert not (tap(90,313)&128) and read('theme')
tap(90,417)
assert not read('theme')
blank()
tap(85,569);typein('YES');assert tap(366,198)&2
typein('Z');step(128);tap(347,569);typein('67*2=')
assert int.from_bytes(string_at(local(3),4),'little')==134
tap(110,79)
assert read('used')==20 and read('count')==1
assert int.from_bytes(string_at(local(3),4),'little')==134
step(131);assert string_at(local(1))==b'YES'
blank()
assert tap(80,700)&96==96
assert tap(382,26)&96==64
typein('ID\n');assert b'ROOT' in term()
tap(198,212);typein('CHECK RAM\n');assert term()==b'MEM',term()
typein('AI RUN SCRIPT\n');assert term()==b'RUN',term()
typein('TABS\n');assert b'TE=112' in term(),term()
pic('term')
assert tap(375,25)&96==96 and read('count')==1
assert tap(116,87)&96==0
assert not read('count')
tap(220,561);assert tap(300,209)&16
load('Hello.ysh');pic('edit')
tap(146,199);print('YSH',term(),flush=True)
assert term()==b'HELLO SID\n67\n12:45'
step(130);load('Budget.ysh');tap(146,199)
assert term()==b'384\nMEM',term()
step(130);load('Count.ypk');tap(156,197)
print('YPK',term(),flush=True)
assert b'INSTALLED' in term()
step(132);tap(160,706);assert read('app')==8
tap(65,593);tap(65,593);tap(258,593)
assert string_at(local(8)+4)==b'COUNTER\n1'
for e in [131,132,133,134,135,139,136]:step(e)
print('full',read('count'),read('used'),flush=True)
assert read('count')==8 and read('used')==1812
pic('loaded')
step(134);typein('KILL NOTES\n')
assert term()==b'CLOSED' and read('count')==7
typein('REMOVE\n');assert term()==b'REMOVED'
blank()
print('Empty after all closed, arena fully cleared',flush=True)
cycles=int(sys.argv[1]) if len(sys.argv)>1 else 5
for i in range(cycles):
    for e in [133,134,136,131,132,135,139]:step(e)
    assert read('count')==7 and read('used')==1720
    for _ in range(7):step(137) if read('app') else tap(120,82)
    assert read('used')==read('count')==0
    assert not any(string_at(ram+symbols['arena'],1824))
print(cycles*7,'open/close ok',flush=True)
