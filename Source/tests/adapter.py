#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Exercise real DPF parameter visibility and transient execution state."""
import ctypes as c
import math
import sys
lib=c.CDLL(sys.argv[1])
lib.pulso_init.argtypes=[c.c_double]
lib.pulso_get.restype=c.c_float
lib.pulso_set.argtypes=[c.c_uint,c.c_float]
lib.pulso_symbol.restype=c.c_char_p
lib.pulso_state.argtypes=[c.c_char_p,c.c_char_p]
lib.pulso_output.restype=c.POINTER(c.c_float)
assert lib.pulso_init(48000)
count=lib.pulso_count()
symbols={lib.pulso_symbol(i).decode():i for i in range(count)}
for name in ('travel','grip','variation','division','room','inertia','a_brake','b_brake'):
    assert lib.pulso_flags(symbols[name])&0x40,name
for name in ('a_pitch','a_fill','a_pan','a_level','hardness','rebound','grain_friction'):
    assert not lib.pulso_flags(symbols[name])&0x50,name
for name,i in symbols.items():
    if name.startswith('motion_'):
        assert lib.pulso_flags(i)&0x40
# Invalid and valid drafts never change a stored host parameter.
snapshot=lambda:[lib.pulso_get(i) for i in range(count) if not lib.pulso_flags(i)&0x10]
before=snapshot()
for payload in (b'2 108 0',b'0 108 nan',b'0 108 0 40 0 42 0 50 0 0 108 0 0 0 125 1 65 trailing'):
    assert lib.pulso_state(b'executionPreview',payload)
    assert lib.pulso_render(512)
    assert snapshot()==before
assert lib.pulso_state(b'executionPreview',b'0 108 0 50 0 42 0 50 0 0 108 0 0 0 125 1 65')
energy=0
for _ in range(30):
    assert lib.pulso_render(512)
    for channel in range(2):
        out=lib.pulso_output(channel)
        for i in range(512):
            assert math.isfinite(out[i])
            energy+=out[i]*out[i]
assert energy>0 and snapshot()==before
lib.pulso_destroy()
print('DPF hidden/retained visibility and validated isolated audition passed')
