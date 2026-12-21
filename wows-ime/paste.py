#!@python@
import fcntl
import os
import socket
import subprocess
import time

COPY = '@wl@/bin/wl-copy'
PASTE = '@wl@/bin/wl-paste'
XDO = '@xdo@/bin/xdotool'
TEXT = 'text/plain;charset=utf-8'


def read(*cmd):
    return subprocess.check_output(cmd, stderr=subprocess.DEVNULL, timeout=2)


def focused():
    return read(XDO, 'getwindowfocus', 'getwindowclassname').strip() == b'steam_app_552990'


def paste(text):
    if not focused():
        return
    types = subprocess.run([PASTE, '--list-types'], capture_output=True, timeout=2).stdout.splitlines()
    if b'x-kde-passwordManagerHint' in types:
        return
    mime = next((t for t in (b'image/png', b'text/uri-list', TEXT.encode(), b'text/plain') if t in types), None)
    if not mime and types:
        mime = types[0]
    previous = read(PASTE, '-n', '-t', mime) if mime else None
    with open(os.path.join(os.environ['XDG_RUNTIME_DIR'], 'wows-clipboard.lock'), 'a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        try:
            deliver(text, previous, mime)
        finally:
            # Give wl-paste's restore notification a chance to reach its watcher.
            time.sleep(0.075)


def deliver(text, previous, mime):
    subprocess.run([COPY, '--sensitive', '-t', TEXT], input=text, check=True, timeout=2)
    try:
        # XWayland needs to acquire the new Wayland selection before Wine asks.
        time.sleep(0.065)
        if read(PASTE, '-n', '-t', TEXT) == text and focused():
            subprocess.run([XDO, 'key', '--delay', '25', 'ctrl+v'], check=True, timeout=2)
            time.sleep(0.16)
    finally:
        # Never overwrite a newer copy made while the game handled the paste.
        if read(PASTE, '-n', '-t', TEXT) == text:
            if previous is None:
                subprocess.run([COPY, '--clear'], check=True, timeout=2)
            else:
                subprocess.run([COPY, '-t', mime], input=previous, check=True, timeout=2)


with socket.socket(fileno=0) as queue:
    while message := queue.recv(4096):
        try:
            paste(message)
        except subprocess.SubprocessError:
            # Losing focus or selection ownership cancels this commit only.
            continue
