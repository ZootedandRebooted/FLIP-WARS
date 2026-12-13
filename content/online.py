# SPDX-License-Identifier: GPL-3.0-only
"""FLIP WARS transport. Only ASCII game events cross this pipe."""
import asyncio
import ssl
import socket
import time
import os
from pathlib import Path
import re
import sys
from urllib.parse import urlsplit

base = Path(__file__).resolve().parent
# Avoid random reads all over a removable card on every Python import.
# A Linux memory file is released by the kernel even if the game exits early.
wheel = base / "websockets-15.0.1-py3-none-any.whl"
if hasattr(os, "memfd_create") and Path("/proc/self/fd").is_dir():
    try:
        fd = os.memfd_create("flipwars-websockets.whl")
        with os.fdopen(fd,"wb",closefd=False) as copy:
            copy.write(wheel.read_bytes())
        os.lseek(fd,0,os.SEEK_SET)
        wheel = Path(f"/proc/self/fd/{fd}")
    except OSError:
        pass
sys.path.insert(0, str(wheel))
from websockets.asyncio.client import connect
from websockets.exceptions import InvalidStatus, InvalidMessage


def relay_url():
    override = Path('/userdata/system/configs/flip-wars/relay.txt')
    url = os.environ.get("FLIP_WARS_RELAY") or (override if override.is_file() else base / 'relay.txt').read_text().strip()
    info = urlsplit(url)
    if not info.hostname or info.username or info.password or info.query or info.fragment:
        raise ValueError("Invalid relay configuration")
    if info.scheme != "wss" and not (info.scheme == "ws" and info.hostname in ("127.0.0.1", "::1", "localhost")):
        raise ValueError("Use WSS for remote connections")
    return url


async def open_relay(url, context):
    # A sleeping cloud instance may return a loading page before it accepts
    # WebSocket upgrades. Only retry before sending HELLO, never replay a turn.
    deadline = time.monotonic() + 85
    delay = 2
    while True:
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            raise TimeoutError()
        try:
            return await connect(url, ssl=context, compression=None, proxy=None, max_size=128,
                           open_timeout=min(15, remaining), ping_interval=8, ping_timeout=10,
                           close_timeout=1)
        except InvalidStatus as exc:
            if exc.response.status_code not in (200, 502, 503, 504):
                raise
        except (InvalidMessage, ConnectionResetError, TimeoutError):
            pass
        await asyncio.sleep(min(delay, max(0, deadline-time.monotonic())))
        delay = min(delay * 2, 8)


def identity(url):
    # Bind the random device credential to this exact relay. A server override
    # must never get a player's normal key. The native process sees only names.
    import hashlib
    import secrets
    import tempfile
    def command():
        line = b''
        while len(line)<112:
            b = os.read(0,1)
            if b==b'\n':return line.decode('ascii').split()
            if not b:raise SystemExit()
            line+=b
        raise ValueError()
    op,sig,rig,*extras=command()
    look=extras[0] if extras else ''
    cut=extras[1] if len(extras)==2 else '0'
    if not re.fullmatch('0|[0-9A-F]{34}',cut):raise ValueError()
    if op!='ENTER' or (extras and (len(extras)>2 or not re.fullmatch('[0-3]{12}',look))):raise ValueError()
    test=sys.argv[1]=='/dev/null'
    path=Path(sys.argv[1])/('producer-'+hashlib.sha256(url.encode()).hexdigest()[:16]+'.key')
    key=secrets.token_hex(32).upper()
    name=''
    def save(handle):
        if test:return
        path.parent.mkdir(mode=0o700,parents=True,exist_ok=True)
        with tempfile.NamedTemporaryFile(dir=path.parent,mode='w',delete=False) as tmp:
            tmp.write(key+' '+handle+'\n')
            tmp.flush()
            os.fsync(tmp.fileno())
        os.replace(tmp.name,path)
    if not test:
        try:
            if path.is_symlink():raise ValueError()
            if path.exists():
                key,name=path.read_text().strip().split()
                if not re.fullmatch('[A-F0-9]{64}',key) or not re.fullmatch('[A-Z][A-Z0-9]{2,9}|-',name):
                    raise ValueError()
                if name=='-':name=''
            else:save('-')
        except (OSError,ValueError):
            print("ERR 11",flush=True)
            raise SystemExit()
    locked=bool(name)
    if not name:
        print("CHOOSE",flush=True)
        k,name=command()
        if k!='NAME' or not re.fullmatch('[A-Z][A-Z0-9]{2,9}',name):raise ValueError()
    return f'{"LAB" if test else "HUB"} {sig} {rig} {name} {key}',locked,lambda:save(name),look,cut


def bound_timer_resolution(loop):
    # This Brick kernel reports 548 seconds for clock_getres even though the
    # monotonic clock advances in microseconds. CPython uses that value as its
    # early-wakeup window, expiring a 15 s handshake on the first I/O event.
    # Limit only this helper's scheduling window to epoll's millisecond tick.
    if getattr(loop,"_clock_resolution",0)>0.1:
        loop._clock_resolution=0.001


async def main():
    bound_timer_resolution(asyncio.get_running_loop())
    url = relay_url()
    if url.startswith("ws://") and not os.environ.get("FLIP_WARS_RELAY") and Path("/userdata/roms").is_dir():
        print("ERR 5", flush=True)
        return
    hello,locked,persist,look,cut=identity(url)
    # Load the trust store and address codec before the connection timer starts.
    context = ssl.create_default_context() if url.startswith("wss://") else None
    urlsplit(url).hostname.encode("idna")
    # Keep all TLS reads, writes and handshake work on the same event loop.
    async with await open_relay(url,context) as socket:
        # A legacy relay expects the original five fields. Appearance goes
        # inside the encrypted WebSocket, never in a URL or HTTP header.
        if look and socket.response.headers.get("X-FlipWars-Look")=="1":
            hello+=' '+look
        await socket.send(hello)
        first=await asyncio.wait_for(socket.recv(),20)
        if first=="TAKEN":
            print("ERR 10" if locked else "TAKEN",flush=True)
            return
        if not isinstance(first,str) or not re.fullmatch(r'WELCOME [A-Z][A-Z0-9]{2,9} [0-9]{1,9}',first):
            print(first if first in ("ERR 2","ERR 3") else "ERR 9",flush=True)
            return
        if not locked:
            try:persist()
            except OSError:
                print("ERR 11",flush=True)
                return
        if socket.response.headers.get("X-FlipWars-Cut")=="1":
            await socket.send("CUT "+cut)
        print(first,flush=True)
        reader=asyncio.StreamReader(limit=160)
        transport,_=await asyncio.get_running_loop().connect_read_pipe(
            lambda:asyncio.StreamReaderProtocol(reader),sys.stdin.buffer)
        async def send():
            while True:
                line=await reader.readline()
                if not line:
                    await socket.send("BYE")
                    os.write(1,b"BYE\n")
                    return
                if not re.fullmatch(rb"[A-Z0-9 ]{1,112}\n",line):
                    return
                await socket.send(line[:-1].decode("ascii"))

        async def receive():
            async for event in socket:
                if not isinstance(event,str) or not re.fullmatch("[A-Z0-9 ]{1,112}",event):
                    break
                print(event,flush=True)

        tasks=[asyncio.create_task(fn()) for fn in (send,receive)]
        try:
            await asyncio.wait(tasks,return_when=asyncio.FIRST_COMPLETED)
        finally:
            for task in tasks:task.cancel()
            await asyncio.gather(*tasks,return_exceptions=True)
            transport.close()


if __name__ == '__main__':
    start = time.monotonic()
    try:
        asyncio.run(main())
    except Exception as problem:
        # No room codes, addresses or player data in diagnostics.
        print("Room transport", type(problem).__name__, round(time.monotonic()-start,2), file=sys.stderr)
        code = 6 if isinstance(problem,ssl.SSLCertVerificationError) else (
            7 if isinstance(problem,socket.gaierror) else 8 if isinstance(problem,TimeoutError) else 9)
        print(f"ERR {code}",flush=True)
