"""Replace both quantized network arrays in a copy of a published player."""
from pathlib import Path
import re
import argparse
def swap(source, replacement):
    pattern=r'constexpr const char (?:value|policy)Bits\[\]\s*=\s*(?:"[A-Za-z0-9+/=]+"\s*)+;'
    out=source
    for name in ('valueBits','policyBits'):
        key=pattern.replace('(?:value|policy)Bits',name)
        old=re.findall(key,out)
        new=re.findall(key,replacement)
        if len(old)!=1 or len(new)!=1:
            raise ValueError('Expected one array named '+name)
        def encoded(block):
            return ''.join(re.findall('"([^"]+)"',block))
        if len(encoded(old[0]))!=len(encoded(new[0])):
            raise ValueError('Network shape does not match the reference for '+name)
        out=out.replace(old[0],new[0])
    return out
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('source',type=Path)
    ap.add_argument('weights',type=Path)
    ap.add_argument('out',type=Path)
    a=ap.parse_args()
    text=swap(a.source.read_text(encoding='utf8'),a.weights.read_text(encoding='utf8'))
    if len(text)>262144:raise ValueError('The assembled source exceeds the EP15 limit')
    with a.out.open('x',encoding='utf8',newline='\n') as file:file.write(text)
    print(len(text),'characters')
