"""After the standard build, run the real policy object against a list model.

Host x86-64 Linux only. Use a trusted local build. This executes the guest
policy code on the host, with the desktop kernel C binding, without QEMU.
All 120 window orders and 5^5 mode vectors are checked with the four
window operations for each target, plus idle, mute and wallpaper. The
model also checks a long trace. Coordinates, physical delivery, pixels,
and integration with a game are outside this model.

Negative control: change one transition in an isolated copy of row_window
so minimizing a normal window closes it. The original policy must reject
the replacement. A revised policy requesting that behavior must validate
the new rows. The same list model must catch the error on command one.
"""
import os
from pathlib import Path
import subprocess as sp
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]


def need(ok, message):
    if not ok:
        raise RuntimeError(message)


def run(*args, **kwargs):
    return sp.run(args, cwd=ROOT, check=True, **kwargs)


def ft01(rows):
    policy = bytearray(b'FT01\x07')
    for state in range(8):
        lane = rows[state::8]
        for i, value in enumerate(lane):
            if i == 255 or lane[i+1] != value:
                policy.extend((i, (value >> 3) & 7, (value >> 6) & 1))
    return policy


def harness(obj, exe):
    run(os.environ.get('CC', 'gcc'), '-std=c11', '-O2', '-Wall', '-Wextra',
        '-Werror', '-m64', '-no-pie', '-Wl,-z,noexecstack', '-Iout', '-Idesk',
        'checks/panel_model.c', 'desk/kernel.c', obj, '-o', exe)


def test(tmp):
    obj, exe = tmp/'objects.o', tmp/'panel'
    obj.write_bytes((ROOT/'out/objects.o').read_bytes())
    asm = tmp/'text'
    run('objcopy', '-O', 'binary', '--only-section=.text', obj, asm)
    addresses = {p[2]: int(p[0], 16) for line in run('nm', obj, capture_output=True,
                 text=True).stdout.splitlines() if len(p := line.split()) == 3 and p[1] == 'T'}
    code = bytearray(asm.read_bytes())
    addr = addresses['native_p64']
    image = tmp/'loop'
    image.write_bytes(code[addr:addr+66])
    need(image.read_bytes() == (ROOT/'receivers/p64f.bin').read_bytes(), 'P64F byte mismatch')
    start = addresses['row_window']
    rows = code[start:start+2048]
    source = 'policies/window.ft01'
    need(ft01(rows) == (ROOT/source).read_bytes(), 'Window source or object mismatch')
    harness(obj, exe)
    run(exe)
    print('Control: state 2, command 3, expected minimized (1), mutant closed (0)', flush=True)
    offset = 3*8+2
    need(rows[offset] == 8, 'Window encoding changed')
    rows[offset] = 0
    replacement = tmp/'changed.rows'
    replacement.write_bytes(rows)
    checker = ROOT/'receivers/.build/check'
    bad = sp.run([checker, source, image, replacement], cwd=ROOT, capture_output=True, text=True)
    need(bad.returncode != 0 and 'Mismatch' in bad.stderr and 'Emperor=None' in bad.stderr,
         f'Expected typed but rejected result, got {bad.stderr}')
    print('Original policy, changed rows:', bad.stderr.strip(), flush=True)
    policy = tmp/'changed.ft01'
    policy.write_bytes(ft01(rows))
    print('Changed policy, changed rows:', flush=True)
    run(checker, policy, image, replacement)
    code[start+offset] = rows[offset]
    asm.write_bytes(code)
    modified = tmp/'modified.o'
    run('objcopy', '--update-section', f'.text={asm}', obj, modified)
    harness(modified, exe)
    caught = sp.run([exe, 'first-only'], capture_output=True, text=True)
    need(caught.returncode == 7 and 'action 3 target 1:' in caught.stderr and
         'mode 0 expected 1' in caught.stderr, f'Unexpected negative result: {caught.stderr}')
    print('PASS unchanged list model caught semantic substitution:', caught.stderr.strip())


if __name__ == '__main__':
    with TemporaryDirectory(prefix='dosp-panel-') as folder:
        test(Path(folder))
