#!/usr/bin/env python3
"""cfdisk_drive.py: drive the real cfdisk in a fake terminal and print its screens.

Used to check the Chapter 1 cfdisk recipe (util-linux 2.39.3). Needs: pip install pexpect pyte.
Usage: python3 tools/cfdisk_drive.py DISK_IMAGE STEP [STEP ...]
A STEP is space-separated words: ENTER UP DOWN LEFT RIGHT HOME, TEXT:abc (typed as is),
SHOW:label (print the screen). Backspace is the character \x7f typed in a quoted $'...' string.
Example (UEFI recipe on a 2G image): see notes/ch1-cfdisk-run.md
"""
ROWS, COLS = 24, 90
scr = pyte.Screen(COLS, ROWS); stream = pyte.ByteStream(scr)
p = pexpect.spawn('/usr/sbin/cfdisk', [sys.argv[1]], dimensions=(ROWS, COLS), env={'TERM': 'xterm', 'LANG': 'C'})
def pump(t=0.6):
    end = time.time() + t
    while time.time() < end:
        try:
            data = p.read_nonblocking(4096, timeout=0.1); stream.feed(data)
        except pexpect.TIMEOUT: pass
        except pexpect.EOF: return False
    return True
def hl():
    out=[]
    for y in range(ROWS):
        row=scr.buffer[y]; txt=''.join(row[x].data for x in range(COLS) if row[x].reverse)
        if txt.strip(): out.append(txt.strip())
    return out
def show(tag):
    print('--- highlighted:', hl())
    print('=== ' + tag); [print(l.rstrip()) for l in scr.display if l.strip()]
KEY = {'HOME': '\x1bOH', 'PGUP': '\x1b[5~', 'ENTER': '\r', 'DOWN': '\x1bOB', 'UP': '\x1bOA', 'LEFT': '\x1bOD', 'RIGHT': '\x1bOC'}
def send(*keys, wait=0.7):
    for k in keys: p.send(KEY.get(k, k))
    pump(wait)
pump(1.5); show('start')
for step in sys.argv[2:]:
    parts = step.split()   # e.g. "ENTER" or "TEXT:512M" or "SHOW:label"
    for part in parts:
        if part.startswith('SHOW:'): show(part[5:])
        elif part.startswith('TEXT:'): send(part[5:])
        else: send(part)
