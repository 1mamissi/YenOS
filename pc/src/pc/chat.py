"""Optional one-turn client for a user-run local model server."""
import argparse
import http.client
import json
import sys


def ask(model, prompt, port, limit):
    if not (1 <= port <= 65535 and 1 <= limit <= 1024):
        raise ValueError('Invalid port or token limit')
    if not prompt.strip() or len(prompt) > 4096:
        raise ValueError('Prompt must contain 1 to 4096 characters')
    conn = http.client.HTTPConnection('127.0.0.1', port, timeout=90)
    try:
        req = {'model': model, 'messages': [{'role': 'user', 'content': prompt}],
               'max_tokens':limit, 'stream':True}
        conn.request('POST', '/v1/chat/completions', json.dumps(req),
                     {'Content-Type':'application/json'})
        r = conn.getresponse()
        if r.status != 200:
            raise RuntimeError('HTTP %d' % r.status)
        total = 0
        while True:
            line = r.readline(65537)
            total += len(line)
            if not line:
                raise RuntimeError('Stream ended before [DONE]')
            if len(line)>65536 or total>4194304:
                raise RuntimeError('Response too large')
            if not line.startswith(b'data:'):
                continue
            data = line[5:].strip()
            if data == b'[DONE]':
                break
            event = json.loads(data)
            if 'error' in event:
                raise RuntimeError('Local model returned an error')
            for choice in event.get('choices', [])[:1]:
                s = choice['delta'].get('content') or ''
                yield ''.join(c for c in s if c.isprintable() or c=='\n')
    finally:
        conn.close()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('model')
    parser.add_argument('prompt', nargs='?')
    parser.add_argument('--port', type=int, default=8080)
    parser.add_argument('--limit', type=int, default=128)
    args = parser.parse_args()
    try:
        prompt = args.prompt or input('> ')
        for piece in ask(args.model, prompt, args.port, args.limit):
            print(piece, end='', flush=True)
        print()
    except (ValueError, RuntimeError, OSError, http.client.HTTPException, KeyError, TypeError, AttributeError) as e:
        sys.exit('Check the local model service and model name. '+str(e))
