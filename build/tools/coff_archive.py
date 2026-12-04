"""Read the named members of a Microsoft COFF static library."""


def archive_members(path):
    data = path.read_bytes()
    if data[:8] != b'!<arch>\n':
        raise ValueError('invalid COFF archive: %s' % path)
    off, strings = 8, b''
    while off < len(data):
        h = data[off:off + 60]
        size = int(h[48:58])
        name = h[:16].decode('ascii').strip()
        body = data[off + 60:off + 60 + size]
        if name == '//':
            strings = body
        elif name == '/':
            pass
        else:
            if name.startswith('/') and name[1:].isdigit():
                start = int(name[1:])
                name = strings[start:strings.index(b'\0', start)].decode('ascii')
            else:
                name = name.rstrip('/')
            yield name, body
        off += 60 + size + (size & 1)
