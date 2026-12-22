"""Pack a six-frame action prior and a separately trained value network."""
from pathlib import Path
import argparse
import base64
import numpy as np
import torch


def encode(path, dims):
    state = torch.load(path, map_location='cpu', weights_only=True)
    blob = bytearray()
    for i, (inputs, outputs) in enumerate(zip(dims, dims[1:])):
        weight = state[f'{2*i}.weight'].numpy()
        bias = state[f'{2*i}.bias'].numpy()
        if weight.shape != (outputs, inputs) or bias.shape != (outputs,):
            raise ValueError(f'Wrong dimensions in {path.name} layer {i}')
        if not np.isfinite(weight).all() or not np.isfinite(bias).all():
            raise ValueError('Non-finite checkpoint')
        scale = np.abs(weight).max(axis=1) / 127
        scale[scale == 0] = 1
        q = np.rint(weight / scale[:, None]).clip(-127, 127).astype(np.int8)
        blob += scale.astype('<f4').tobytes()
        blob += bias.astype('<f4').tobytes()
        blob += q.T.copy().tobytes()
    return base64.b64encode(blob).decode('ascii')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('prior', type=Path)
    parser.add_argument('value', type=Path)
    parser.add_argument('dest', type=Path)
    args = parser.parse_args()
    raw = {
        'value': encode(args.value / 'value.pt', (144, 96, 64, 16)),
        'policy': encode(args.prior / 'policy.pt', (240, 160, 112, 56)),
    }
    args.dest.parent.mkdir(parents=True, exist_ok=True)
    with args.dest.open('x', encoding='utf-8', newline='\n') as f:
        for name, value in raw.items():
            f.write(f'constexpr const char {name}Bits[] =\n')
            for i in range(0, len(value), 120):
                f.write('"' + value[i:i+120] + '"\n')
            f.write(';\n')
