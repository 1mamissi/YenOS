"""Standalone tests. No downloads, model server or external network required."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
from http.server import BaseHTTPRequestHandler, HTTPServer
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'src/pc'))
from chat import ask

def run(*args, ok=True):
    r=subprocess.run([str(root/'build/yen'),*args],capture_output=True,timeout=5)
    assert (r.returncode==0 if ok else r.returncode in (1,2)),(r.returncode,r.stderr)
    return (r.stdout if ok else r.stderr).decode().strip()

for q,answer in [('check ram','MEM'),('show files','LS'),('system version','SYS'),
                 ('save notes','SAVE'),('edit script','EDIT'),('run script','RUN'),
                 ('open browser','WEB'),('do math','CALC'),('timer','CLOCK'),
                 ('zzzzzz','UNSURE / TRY HELP')]:
    assert run('ai',q)==answer,(q,run('ai',q))
with tempfile.TemporaryDirectory() as d:
    f=Path(d)/'case.ysh'
    for program,want,ok in [
        ('SET 0\n'+'ADD 1\n'*50000+'SHOW','50000',True),
        ('repeat 3\r\nrepeat 4\r\nadd 7\r\nend\r\nend\r\nshow','84',True),
        ('REPEAT 4\nSHOW','MISSING END',False),
        ('END','UNEXPECTED END',False),
        ('SET 99999\nMUL 99999','OVERFLOW',False),
        ('REPEAT 99999\nREPEAT 20\nADD 0\nEND\nEND','STEP LIMIT',False),
        ('x'*1048577,'Expected ASCII YSH up to 1 MiB',False)]:
        f.write_bytes(program.encode())
        assert run(str(f),ok=ok)==want
print('PC classifier, 50000 additions, loops, size and error limits OK')

class Fixture(BaseHTTPRequestHandler):
    def do_POST(self):
        x=json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        assert self.path=='/v1/chat/completions' and x['model']=='fixture'
        assert x['messages'][0]['content']=='测试' and x['max_tokens']==32
        self.send_response(200)
        self.end_headers()
        for word in ['测','试']:
            self.wfile.write(b'data: '+json.dumps({'choices':[{'delta':{'content':word}}]}).encode()+b'\n\n')
        self.wfile.write(b'data: [DONE]\n\n')
with HTTPServer(('127.0.0.1',0),Fixture) as server:
    t=threading.Thread(target=server.handle_request,daemon=True)
    t.start()
    assert ''.join(ask('fixture','测试',server.server_port,32))=='测试'
    t.join(2)
print('Loopback streaming protocol OK (mock only)')
