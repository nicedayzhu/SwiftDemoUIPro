"""Restricted KV3 v5 layout reader/writer for the upstream 0.1.8 demo HUD.
Requires python -m pip install lz4. No game installation is read or written.
"""
from copy import deepcopy
import struct
import lz4.block

LAYOUT = "panorama/layout/hud/huddemocontroller.vxml_c"


class Array(list):
    """Untyped KV3 array (other lists are typed object arrays)."""


def unpack(content):
    if content[40:44] != b'LaCo':
        raise ValueError('Expected layout at last block')
    pos, size = struct.unpack_from('<II',content,44)
    pos += 44
    block = content[pos:]
    head = list(struct.unpack_from('<30I',block))
    if len(block)!=size or head[0]!=0x4b563305 or head[5]!=1 or any(head[i] for i in (9,14,15,16,17,23,25)):
        raise ValueError('Unsupported layout resource')
    sep = 120 + head[19]
    a = lz4.block.decompress(block[120:sep],uncompressed_size=head[18])
    b = lz4.block.decompress(block[sep:],uncompressed_size=head[20])
    return content[:pos], head, a, b


def decode(head,a,b):
    strings = a[:head[7]].decode().split('\0')[:-1]
    aux = iter(struct.unpack_from('<%di'%head[8],a,(head[7]+3)&~3))
    if next(aux)!=len(strings):
        raise ValueError('Bad string count')
    lengths = iter(struct.unpack_from('<%di'%head[27],b))
    pos = head[27]*4
    sizes = iter(b[pos:pos+head[22]])
    pos = (pos+head[22]+3)&~3
    ints = iter(struct.unpack_from('<%di'%head[24],b,pos))
    types = iter(b[pos+head[24]*4:-4])

    def string():
        n = next(ints)
        return strings[n] if n>=0 else ''
    def parse(kind=None):
        if kind is None:
            kind = next(types)
        if kind==9:
            return {string():parse() for _ in range(next(lengths))}
        if kind==6:
            return string()
        if kind==8:
            return Array(parse() for _ in range(next(ints)))
        if kind==24 and next(types)==9:
            return [parse(9) for _ in range(next(sizes))]
        if kind==25 and next(types)==11:
            return tuple(next(aux) for _ in range(next(sizes)))
        raise ValueError('Unexpected layout type: %d'%kind)
    tree = parse()
    if any(next(stream,None) is not None for stream in (types,sizes,lengths,ints,aux)):
        raise ValueError('Trailing data in layout')
    return tree,strings


def encode(head,tree,strings):
    ids={s:i for i,s in enumerate(strings)}
    def key(s):
        return ids.setdefault(s,len(ids)) if s else -1
    types, sizes = bytearray(), bytearray()
    lengths, ints, aux = [],[],[]
    def emit(v,typed=False):
        if isinstance(v,dict):
            if not typed:
                types.append(9)
            lengths.append(len(v))
            for k,item in v.items():
                ints.append(key(k))
                emit(item)
        elif isinstance(v,str):
            types.append(6)
            ints.append(key(v))
        elif isinstance(v,Array):
            types.append(8)
            ints.append(len(v))
            for item in v:
                emit(item)
        elif isinstance(v,tuple):
            types.extend([25,11])
            sizes.append(len(v))
            aux.extend(v)
        else:
            types.extend([24,9])
            sizes.append(len(v))
            for item in v:
                emit(item,True)
    emit(tree)
    def words(items):
        return struct.pack('<%di'%len(items),*items)
    def pad(data):
        return data + bytes((-len(data))%4)
    pool = b''.join(s.encode()+b'\0' for s in ids)
    a=pad(pool)+words([len(ids)]+aux)
    b=words(lengths)+pad(sizes)+words(ints)+types+b'\x00\xdd\xee\xff'
    h=head[:]
    arrays=types.count(24)+types.count(8)
    h[7:9]=len(pool),len(aux)+1
    h[10:13]=len(types),len(lengths)+((arrays+types.count(25))<<16),len(a)+len(b)
    h[18],h[20],h[22],h[24]=len(a),len(b),len(sizes),len(ints)
    h[26:30]=len(types)-len(sizes),len(lengths),arrays,sum(sizes)-len(aux)+types.count(8)
    return h,a,b


def panels(tree):
    result={}
    def visit(v):
        if isinstance(v,dict):
            for entry in v.get('vecChildren',[]):
                if entry.get('eType')=='PANEL_ATTRIBUTE' and entry.get('name')=='id':
                    result[entry['child']['name']]=v
            for child in v.values():
                visit(child)
        elif isinstance(v,list):
            for child in v:
                visit(child)
    visit(tree)
    return result


def add_handles(content):
    prefix, h, a, b = unpack(content)
    tree, strings = decode(h,a,b)
    if encode(h,tree,strings)!=(h,a,b):
        raise ValueError('Input did not round-trip, refusing to repack')
    ids=panels(tree)
    if 'SwiftResizeGrip' in ids:
        raise ValueError('Expected the original layout')
    speaker=ids['SwiftDemoVoiceDragHandle']
    grip=deepcopy(speaker)
    grip['vecChildren']=[attr for attr in grip['vecChildren']
                         if attr['eType']=='PANEL_ATTRIBUTE' and attr['name']!='class']
    for attr in grip['vecChildren']:
        if attr['name']=='id':
            attr['child']['name']='SwiftResizeGrip'
        if attr['name']=='draggable':
            draggable=deepcopy(attr)
    ids['SwiftDemoVoiceHeaderToggle']['vecChildren'].insert(2,draggable)
    ids['SwiftDemoVoiceDock']['vecChildren'].append(grip)
    h,a,b=encode(h,tree,strings)
    ca,cb=[lz4.block.compress(v,store_size=False) for v in (a,b)]
    h[19],h[21],h[13]=len(ca),len(cb),len(ca)+len(cb)
    block=struct.pack('<30I',*h)+ca+cb
    out=bytearray(prefix)+block
    struct.pack_into('<I',out,0,len(out))
    struct.pack_into('<I',out,48,len(block))
    if decode(*unpack(out)[1:])[0]!=tree:
        raise ValueError('Re-encoded layout differs')
    return out
