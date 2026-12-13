# SPDX-License-Identifier: GPL-3.0-only
"""Create the file to share with your friend and put on both cards."""
import argparse
from pathlib import Path
from urllib.parse import urlsplit


def address(value):
    parsed=urlsplit(value)
    if (parsed.scheme not in ("https","wss") or not parsed.hostname or parsed.username is not None
            or parsed.password is not None or parsed.query or parsed.fragment
            or parsed.path not in ("","/","/flipwars/1") or any(c.isspace() for c in value)):
        raise ValueError("Use your relay's HTTPS or WSS address with no password, query or other path.")
    if parsed.port==0:
        raise ValueError("Invalid port")
    return 'wss://'+parsed.netloc+'/flipwars/1'


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("endpoint")
    parser.add_argument("--output",type=Path,default=Path("relay.txt"))
    args=parser.parse_args()
    try:
        url=address(args.endpoint)
        with args.output.open("x",encoding="ascii") as f:
            f.write(url+"\n")
    except (ValueError,OSError) as exc:
        parser.error(str(exc))
    print('Copy',args.output,'to system/configs/flip-wars/relay.txt on both cards.')
