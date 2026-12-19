"""Rebuild the embedded Source 2 Panorama layout and script in the v0.1.8 v2 menu archive.
Requires lz4. Usage: python tools/build_resizable_menu.py upstream.vpk custom.vpk
"""
from pathlib import Path
import hashlib
import struct
import sys
import zlib

SCRIPT = Path(__file__).resolve().parents[1] / "addon/panorama/scripts/hud/swift_demo_voice.js"
TARGET = "panorama/scripts/hud/swift_demo_voice.vjs_c"

def digest(data):
    return hashlib.md5(data, usedforsecurity=False).digest()

def read_archive(data):
    sig, version, length, size, chunks, hashes, signature = struct.unpack_from("<7I",data)
    if (sig,version,chunks,hashes,signature)!=(0x55aa1234,2,0,48,0):
        raise ValueError("Expected the standalone v0.1.8 embedded VPK")
    tree=bytearray(data[28:28+length])
    body=data[28+length:-48]
    if len(body)!=size or data[-48:]!=digest(tree)+digest(b"")+digest(data[:-16]):
        raise ValueError("Archive integrity check failed")
    entries={}
    cursor=0
    def word():
        nonlocal cursor
        end=tree.index(0,cursor)
        text=tree[cursor:end].decode()
        cursor=end+1
        return text
    while ext:=word():
        while directory:=word():
            while name:=word():
                crc, preload, archive, start, count, mark=struct.unpack_from("<IHHIIH",tree,cursor)
                content=body[start:start+count]
                if (preload,archive,mark)!=(0,32767,65535) or len(content)!=count or zlib.crc32(content)!=crc:
                    raise ValueError("Invalid entry: "+name)
                entries[directory+"/"+name+"."+ext]=(cursor,content)
                cursor+=18
    return tree,entries

def script_data(resource):
    size, version, offset, blocks=struct.unpack_from("<4I",resource)
    if (size,version,offset,blocks)!=(len(resource),0x4000c,8,2) or resource[28:32]!=b"DATA":
        raise ValueError("Unexpected VJS header")
    start,count=struct.unpack_from("<II",resource,32)
    if start+32+count!=size:
        raise ValueError("Unexpected VJS layout")
    return start+32

def build(source,destination):
    if source.resolve()==destination.resolve():
        raise ValueError("Keep the original VPK")
    from menu_layout import LAYOUT, add_handles
    data=source.read_bytes()
    tree,entries=read_archive(data)
    script=SCRIPT.read_bytes()
    layout=add_handles(entries[LAYOUT][1])
    body=bytearray()
    for path,(cursor,content) in entries.items():
        if path==LAYOUT:
            content=layout
        if path==TARGET:
            resource=bytearray(content[:script_data(content)])+script
            struct.pack_into("<I",resource,0,len(resource))
            struct.pack_into("<I",resource,36,len(script))
            content=resource
        struct.pack_into("<I",tree,cursor,zlib.crc32(content))
        struct.pack_into("<II",tree,cursor+8,len(body),len(content))
        body.extend(content)
    out=bytearray(data[:28])+tree+body+digest(tree)+digest(b"")
    struct.pack_into("<I",out,12,len(body))
    out.extend(digest(out))
    _,result=read_archive(out)
    payload=result[TARGET][1]
    if payload[script_data(payload):]!=script or any(result[p]!=entries[p] for p in entries if p not in (TARGET,LAYOUT)) or result[LAYOUT][1]!=layout:
        raise ValueError("Repacked resource mismatch")
    destination.write_bytes(out)
    print(len(result),"entries verified, VJS bytes:",len(script))

if __name__=="__main__":
    build(Path(sys.argv[1]),Path(sys.argv[2]))
