"""Pack the tiny, hand-drawn UI alphabet. No font dependency."""
from pathlib import Path
base=Path(__file__).resolve().parent
def glyphs():
    result={}
    for line in (base/'han.strokes').read_text().splitlines():
        if not line or line.startswith('#'):continue
        char,*paths=line.split()
        assert char not in result
        r=[0]*12
        for s in paths:
            assert len(s)%2==0 and len(s)>=4,(char,s)
            pts=[(int(x,16),int(y,16)) for x,y in zip(s[::2],s[1::2])]
            for (x,y),(xx,yy) in zip(pts,pts[1:]):
                n=max(1,abs(xx-x),abs(yy-y))
                for k in range(n+1):
                    u=x+((xx-x)*k+n//2)//n
                    v=y+((yy-y)*k+n//2)//n
                    r[v]|=1<<u
        result[char]=r
    return result
def pack():
    g=glyphs()
    assert len(g)<=128
    def encode(s):
        return ''.join(chr(92)+format(128+list(g).index(c),'03o') if ord(c)>127 else c for c in s)
    with (base.parent.parent/'build'/'han.h').open('w') as out:
        out.write('static const H han[][12]={\n')
        for ch,rows in g.items():out.write('{'+','.join(str(n) for n in rows)+'},\n')
        out.write('};\n')
        out.write('static const char *const labels[][2]={\n')
        for s in (base/'zh.txt').read_text().splitlines():
            a,b=s.split('|')
            out.write('{"'+a+'","'+encode(b)+'"},\n')
        out.write('};\n')
        for name,s in {'ZH':'简体中文','DATE':'年月日','TABWEB':'网页','TABMATH':'计算','LANG':'语言'}.items():
            out.write('#define '+name+' "'+encode(s)+'"\n')
if __name__=='__main__':pack()
if __name__=='__main__':
    with (base.parent.parent/'build'/'codes.h').open('w') as out:
        out.write('static const H nativeChars[]={'+','.join(str(ord(ch)) for ch in glyphs())+'};\n')
