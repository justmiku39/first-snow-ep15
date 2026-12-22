import base64,torch as t, numpy as np
from pathlib import Path
with open('weights.inl','w',encoding='utf-8') as f:
    for name in ('value','policy'):
        z=t.load(name+'.pt',map_location='cpu',weights_only=True)
        data=b''
        for layer in (0,2,4):
            a=z[f'{layer}.weight'].numpy()
            s=np.abs(a).max(axis=1)/127
            w=(a/s[:,None]).round().astype('int8')
            b=z[f'{layer}.bias'].numpy()
            data+=s.tobytes()+b.tobytes()+w.T.copy().tobytes()
        b64=base64.b64encode(data).decode()
        f.write(f'constexpr const char {name}Bits[] =\n')
        for i in range(0,len(b64),120):f.write('"'+b64[i:i+120]+'"\n')
        f.write(';\n')
        print(name,len(data),len(b64))
