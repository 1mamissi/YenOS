from zipfile import ZipFile,ZipInfo,ZIP_DEFLATED
from struct import pack
from pathlib import Path
with ZipFile("build/unsigned.apk") as source, ZipFile("build/aligned.apk","w") as out:
    for name in source.namelist()+['classes.dex']:
        data=Path('build/dex/classes.dex').read_bytes() if name=='classes.dex' else source.read(name)
        z=ZipInfo(name)
        if name=='resources.arsc':
            pad=-(out.fp.tell()+30+len(name.encode()))%4
            if pad:z.extra=pack('<HH',0xcafe,pad)+bytes(pad)
        else:z.compress_type=ZIP_DEFLATED
        out.writestr(z,data)
