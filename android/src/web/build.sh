#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
make -s -C src
python3 src/vm/embed.py
clang --target=wasm32 -O2 -ffreestanding -fno-builtin -nostdlib -Ibuild src/vm/machine.c -Wl,--no-entry,--export=advance,--export=screen,--export=saved,--export=inbox,--export=scalar,--export=tiles,--export=enableFont,--strip-all -Wl,-z,stack-size=12288 -o build/yen.wasm
python3 - <<'PY'
from pathlib import Path
import base64
page=Path('src/web/index.html').read_text()
data=base64.b64encode(Path('build/yen.wasm').read_bytes()).decode()
Path('YenOS-Lab-0.5.html').write_text(page.replace('WASM_SOURCE',data).replace('OFFLINE_DOC',base64.b64encode(Path('src/bridge/home.html').read_bytes()).decode()))
PY
