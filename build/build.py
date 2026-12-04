#!/usr/bin/env python3
"""Build one Call of Duty 2 converter DLL with Visual C++ .NET 2003 (7.1) and compare it with the original.

Uses Python 3's standard library and build/sources/<module>.json. The build compiles and links; it never
executes or loads the resulting image.

Examples (run from the repository root):
    python -I build/build.py --module all --vc7 <Vc7> --sdk <sdk> --dxsdk-summer2004 <dir> --dxsdk-dec2004 <dir> --nvdds <dir> --identical --strict
    python -I build/build.py --module light --vc7 <Vc7> --sdk <sdk> --dxsdk-dec2004 <dir> --nvdds <dir> --identical
    python -I build/build.py --module aitype --vc7 <Vc7> --sdk <sdk> --identical

--identical writes <module>_identical.dll with only the link timestamp (and debug GUID/age) restored;
the printed SHA-256 decides identity.
"""
from __future__ import annotations

import argparse
import contextlib
import hashlib
import importlib.util
import json
import os
import struct
import subprocess
import sys
import tempfile
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
PLACES = {}

EXPECTED = {
    'bin/cl.exe': '2ecf86a3edfd3deae498e08298e210e984537ce9e11759930561e43f40bd2515',
    'bin/link.exe': '0d5f9712d0da843d787bf4ce4e678abc6b737940996706b2c86101eac9df3e3c',
    'lib/libcmt.lib': '6e2b3742e58245de52149137f64281b73db1487a07a31e165fff269fbf9b2ee8',
}
CREATE_NO_WINDOW = 0x08004000 if os.name == 'nt' else 0   # no window + BELOW_NORMAL priority


def stamp_module():
    spec = importlib.util.spec_from_file_location('deffiles_stamp_meta', HERE / 'stamp_meta.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def links_module():
    spec = importlib.util.spec_from_file_location('deffiles_compile_links', HERE / 'tools' / 'compile_links.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def sha256(p):
    h = hashlib.sha256()
    with open(p, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def place(p):
    """Manifest path: '{name}/rest' is under a folder given on the command line, anything else is relative to the repository."""
    if p.startswith('{'):
        key, _, rest = p[1:].partition('}')
        if PLACES.get(key) is None:
            raise SystemExit('this module needs --%s (see build/README.md)' % key.replace('_', '-'))
        return PLACES[key] / rest.lstrip('/')
    return ROOT / p


def tool_env(vc7):
    env = os.environ.copy()
    for k in ('CL', '_CL_', 'LINK', '_LINK_', 'INCLUDE', 'LIB', 'LIBPATH'):
        env.pop(k, None)
    extra = [vc7 / 'bin']
    for rel in ('../Common7/IDE', '../Common7/Tools', '../Common7/Tools/bin'):
        d = (vc7 / rel).resolve()
        if d.is_dir():
            extra.append(d)
    env['PATH'] = os.pathsep.join([str(d) for d in extra] + [env.get('PATH', '')])
    return env


def run(cmd, cwd, env, timeout=600):
    r = subprocess.run(cmd, cwd=str(cwd), env=env, capture_output=True, timeout=timeout, creationflags=CREATE_NO_WINDOW)
    return r.returncode, (r.stdout + r.stderr).decode('mbcs' if os.name == 'nt' else 'utf-8', 'replace')


SUBST_DRIVE = 'W:'
SUBST_CREATED = []


def subst_target():
    """Directory the drive T: is mapped to by `subst`, or None."""
    r = subprocess.run(['subst'], capture_output=True, text=True, creationflags=CREATE_NO_WINDOW)
    for line in r.stdout.splitlines():
        if line.upper().startswith(SUBST_DRIVE + '\\'):
            return line.split('=>', 1)[1].strip()
    return None


def stage_root(root_dir):
    """Map T: to root_dir, for rooted __FILE__ paths (leading backslash).

    Creates the mapping when T: is free, reuses it when it already points at root_dir and refuses otherwise.
    Only a mapping created here is removed at the end (unstage_root).
    """
    root_dir.mkdir(parents=True, exist_ok=True)
    cur = subst_target()
    if cur is not None:
        if os.path.normcase(os.path.abspath(cur)) == os.path.normcase(str(root_dir)):
            return
        raise SystemExit('drive %s is already in use (%s); free it or map it to %s' % (SUBST_DRIVE, cur, root_dir))
    if os.path.exists(SUBST_DRIVE + '\\'):
        raise SystemExit('drive %s is already in use by a real drive' % SUBST_DRIVE)
    r = subprocess.run(['subst', SUBST_DRIVE, str(root_dir)], capture_output=True, text=True, creationflags=CREATE_NO_WINDOW)
    if r.returncode:
        raise SystemExit('subst %s failed: %s' % (SUBST_DRIVE, r.stdout + r.stderr))
    SUBST_CREATED.append(SUBST_DRIVE)


def unstage_root():
    if not SUBST_CREATED:
        return
    with stage_lock(HERE / 'root'):      # never pull the drive away from another process's compile
        for d in SUBST_CREATED:
            subprocess.run(['subst', d, '/D'], capture_output=True, creationflags=CREATE_NO_WINDOW)
    SUBST_CREATED.clear()


@contextlib.contextmanager
def stage_lock(root_dir, timeout=1800):
    """Exclusive use of the shared rooted stage (root_dir/.stage.lock), held from the staged copy through cl's exit.

    Builds of different modules stage different sources at the same rooted path (light/image_load.cpp and
    material's image_load.cpp both become \\projects\\cod2src\\converters\\material\\image_load.cpp), so concurrent
    builds must not interleave. The byte-range lock is released by the OS if the process dies.
    """
    import msvcrt
    root_dir.mkdir(parents=True, exist_ok=True)
    fh = open(root_dir / '.stage.lock', 'a+b')
    start = time.time()
    try:
        while True:
            try:
                fh.seek(0)
                msvcrt.locking(fh.fileno(), msvcrt.LK_NBLCK, 1)
                break
            except OSError:
                if time.time() - start > timeout:
                    raise SystemExit('timed out waiting for %s' % (root_dir / '.stage.lock'))
                time.sleep(0.2)
        try:
            yield
        finally:
            fh.seek(0)
            msvcrt.locking(fh.fileno(), msvcrt.LK_UNLCK, 1)
    finally:
        fh.close()


def compile_all(man, vc7, sdk, out, env, only=None):
    (out / 'obj').mkdir(parents=True, exist_ok=True)
    creators = man.get('precompiled_headers', {})
    headers = {creator: header for header, creator in creators.items()}
    selected = set(only or ())
    if only and creators:
        for tu in man['translation_units']:
            header = tu.get('use_pch')
            if not header:
                continue
            creator = creators[header]
            if creator in only:
                selected.add(tu['obj'])
            if tu['obj'] in selected or not (out / 'obj' / tu['obj']).exists():
                selected.add(creator)
    # Preserve manifest order for LINK. CL requires a creator before its first consumer.
    units = {tu['obj']: tu for tu in man['translation_units']}
    compile_order = {}
    for tu in units.values():
        if tu.get('use_pch'):
            creator = creators[tu['use_pch']]
            compile_order[creator] = units[creator]
        compile_order[tu['obj']] = tu
    for tu in compile_order.values():
        if only and tu['obj'] not in selected and (out / 'obj' / tu['obj']).exists():
            continue
        src = ROOT / tu['source']
        work = out / 'work' / tu['obj'][:-4]
        work.mkdir(parents=True, exist_ok=True)
        obj = out / 'obj' / tu['obj']
        # __FILE__ is whatever name cl is given. The original project passed the file relative to its directory, so the
        # source is compiled with cwd = its directory and the bare name. An optional "compile_path" (relative, e.g.
        # "trees\mksrc\src\universal\q_shared.c") stages a copy under work/stage and compiles it by that path instead.
        cwd, name = src.parent, src.name
        cp = tu.get('compile_path')
        rooted_stage = None
        if cp and cp.startswith('\\'):
            # rooted path: the copy lives at build/root/<cp>, T: maps to build/root, cl runs in T:<dir of cp> with the bare name
            root = HERE / 'root'      # an existing mapping to this folder is reused
            stage_root(root)
            staged = root / cp.lstrip('\\')
            staged.parent.mkdir(parents=True, exist_ok=True)
            rooted_stage = (root, staged, src.read_bytes())    # written under the stage lock right before cl runs
            cwd, name = Path(SUBST_DRIVE + os.path.dirname(cp)), cp
        elif cp:
            staged = work / 'stage' / cp
            staged.parent.mkdir(parents=True, exist_ok=True)
            staged.write_bytes(src.read_bytes())
            cwd, name = work / 'stage', cp
        # Optional per-module include directories (relative to the repository root): include_dirs_first are searched BEFORE
        # the source's own directory (per-DLL header revisions: light/utils.h = June 2005 shadows converters/shared/utils.h =
        # September 2005, see README.md), include_dirs after the toolchain (DirectX 9 SDK headers).
        first = ['/I' + str(place(p)) for p in man.get('include_dirs_first', [])]
        after = ['/I' + str(place(p)) for p in man.get('include_dirs', [])]
        cmd = [str(vc7 / 'bin' / 'cl.exe'), *man['compile_flag_sets'][tu['flags']], *first, '/I' + str(src.parent),
               '/I' + str(ROOT / 'src'), '/I' + str(vc7 / 'include'), '/I' + str(sdk / 'include'), *after,
               '/Fo' + str(obj), '/Fd' + str(work / 'compiler.pdb'), name]
        # VC7 automatic PCH creation hangs under a TMP/TEMP override .
        # Give each object its own PCH path instead of writing it beside the source.
        header = headers.get(tu['obj']) or tu.get('use_pch')
        if header:
            creator = creators[header]
            pch = out / 'work' / Path(creator).stem / 'shared.pch'
            switch = '/Yc' if tu['obj'] == creator else '/Yu'
            cmd[-1:-1] = [switch + header, '/Fp' + str(pch)]
            e = dict(env)
        elif any(flag.startswith('/YX') for flag in man['compile_flag_sets'][tu['flags']]):
            # Always start without a PCH: reusing one from an earlier build changes template emission order (measured on
            # xmodel's NvTriStrip objects: a warm PCH gives 178 differing bytes, a cold build is identical).
            (work / 'auto.pch').unlink(missing_ok=True)
            cmd.insert(-1, '/Fp' + str(work / 'auto.pch'))
            e = dict(env)
        else:
            e = dict(env, TMP=str(work), TEMP=str(work))
        # Optional "compile_links" {absolute link path: target relative to the repository root}: directory junctions that
        # exist only while cl runs (material.dll: header __FILE__ 'e:\trees\cod2src\converters\material\parse.h'; guard rules
        # in tools/compile_links.py and README.md).
        # Both shared resources (the rooted stage and the compile_links junctions) are used under the stage lock.
        links = {k: place(v) for k, v in man.get('compile_links', {}).items()}
        with stage_lock(HERE / 'root') if (rooted_stage or links) else contextlib.nullcontext():
            with links_module().compile_links(links):
                if rooted_stage:
                    rooted_stage[1].write_bytes(rooted_stage[2])
                code, text = run(cmd, cwd, e)
        (work / 'compile.log').write_text(text, encoding='utf-8')
        if code or not obj.exists():
            raise SystemExit('compile failed: %s\n%s' % (tu['source'], text))
        print('compiled', tu['source'], '(%s)' % tu['flags'])


def make_sdk_archive(librarian, source, members, library, env, exclude=False):
    # The physical member order also contributes to the VC7 Rich producer order.
    spec = importlib.util.spec_from_file_location('coff_archive', HERE / 'tools' / 'coff_archive.py')
    archive = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(archive)
    selected = set(members)
    if exclude:
        missing = selected.difference(name for name, _ in archive.archive_members(source))
        if missing:
            raise SystemExit('members missing from %s: %s' % (source, ', '.join(sorted(missing))))
        cmd = [librarian, '/nologo', '/OUT:' + str(library)]
        cmd.extend('/REMOVE:' + member for member in members)
        return run(cmd + [str(source)], library.parent, env)
    with tempfile.TemporaryDirectory(dir=library.parent) as staging:
        extracted = {}
        for member, data in archive.archive_members(source):
            if member in selected:
                obj = Path(staging) / Path(member).name
                if obj.exists():
                    raise SystemExit('duplicate member filename in %s: %s' % (source, obj.name))
                obj.write_bytes(data)
                extracted[member] = obj
        missing = selected.difference(extracted)
        if missing:
            raise SystemExit('members missing from %s: %s' % (source, ', '.join(sorted(missing))))
        rsp = Path(staging) / 'members.rsp'
        rsp.write_text('\n'.join('"%s"' % extracted[m] for m in members) + '\n', encoding='ascii')
        return run([librarian, '/nologo', '/OUT:' + str(library), '@' + str(rsp)], staging, env)


def link_all(man, vc7, sdk, out, env):
    dll = out / (man['module'] + '.dll')
    archived = set()
    archives = {}
    for name, members in man.get('static_libraries', {}).items():
        library = out / (name + '.lib')
        librarian = str(vc7 / 'bin' / 'lib.exe')
        if isinstance(members, dict):
            exclude = 'exclude_members' in members
            if exclude and 'members' in members:
                raise SystemExit('choose either members or exclude_members for %s' % name)
            member_names = members['exclude_members'] if exclude else members['members']
            if ('source_library' in members) == ('vc_library' in members):
                raise SystemExit('choose either source_library or vc_library for %s' % name)
            source = (vc7 / 'lib' / members['vc_library'] if 'vc_library' in members
                      else place(members['source_library']))
            code, text = make_sdk_archive(librarian, source, member_names, library, env, exclude=exclude)
        else:
            cmd = [librarian, '/nologo', '/OUT:' + str(library)]
            cmd += [str(out / 'obj' / member) for member in members]
            archived.update(members)
            code, text = run(cmd, out, env)
        (out / (name + '_archive.log')).write_text(text, encoding='utf-8')
        if code:
            raise SystemExit('archive failed: %s\n%s' % (name, text))
        archives['@' + name] = str(library)
    flags = list(man['link_flags']) + ['/OUT:' + str(dll), '/MAP:' + str(out / (man['module'] + '.map')),
                                       '/LIBPATH:' + str(out), '/LIBPATH:' + str(vc7 / 'lib'), '/LIBPATH:' + str(sdk / 'lib')]
    inputs = [str(out / 'obj' / t['obj']) for t in man['translation_units'] if t['obj'] not in archived]
    libraries = [archives.get(name, str(place(name)) if '/' in name else name)
                 for name in man.get('link_libraries', [])]
    rsp = out / (man['module'] + '.rsp')
    rsp.write_text('\n'.join('"' + a + '"' for a in flags + inputs + libraries) + '\n', encoding='ascii')
    code, text = run([str(vc7 / 'bin' / 'link.exe'), '@' + str(rsp)], out, env)
    (out / 'link.log').write_text(text, encoding='utf-8')
    if code:
        print(text[-4000:])
        raise SystemExit('link.exe failed (exit %d)' % code)
    return dll


def pe_sections(path):
    d = Path(path).read_bytes()
    pe = struct.unpack_from('<I', d, 0x3C)[0]
    nsec, = struct.unpack_from('<H', d, pe + 6)
    optsz, = struct.unpack_from('<H', d, pe + 20)
    out = {}
    for i in range(nsec):
        o = pe + 24 + optsz + 40 * i
        name = d[o:o + 8].rstrip(b'\0').decode('latin1')
        vs, va, rs, rp = struct.unpack_from('<IIII', d, o + 8)
        out[name] = (vs, va, rs, d[rp:rp + rs])
    return d, out


def report(ours, original):
    a, b = Path(ours).read_bytes(), Path(original).read_bytes()
    n = min(len(a), len(b))
    diff = [i for i in range(n) if a[i] != b[i]]
    lines = ['file size : ours %d, original %d' % (len(a), len(b)),
             'file bytes: %d differing in common part%s' % (len(diff), (', first at 0x%X, last at 0x%X' % (diff[0], diff[-1])) if diff else '')]
    _, sa = pe_sections(ours)
    _, sb = pe_sections(original)
    for name in sorted(set(sa) | set(sb)):
        if name not in sa or name not in sb:
            lines.append('%-7s only in %s' % (name, 'ours' if name in sa else 'original'))
            continue
        x, y = sa[name], sb[name]
        m = min(len(x[3]), len(y[3]))
        dd = [i for i in range(m) if x[3][i] != y[3][i]]
        lines.append('%-7s vsize ours 0x%X / orig 0x%X  raw 0x%X / 0x%X  differing %d%s' % (
            name, x[0], y[0], x[2], y[2], len(dd), (' first +0x%X' % dd[0]) if dd else ''))
    sm = stamp_module()
    ra, rb = sm.parse_rich(a), sm.parse_rich(b)
    lines.append('Rich ours    : %s' % (sorted((c >> 16, c & 0xFFFF, k) for c, k in ra[3]) if ra else None))
    lines.append('Rich original: %s' % (sorted((c >> 16, c & 0xFFFF, k) for c, k in rb[3]) if rb else None))
    return '\n'.join(lines)


def stamp(data, policy):
    """Restore COFF and export timestamps, plus CodeView metadata when the module records it."""
    d = bytearray(data)
    pe = struct.unpack_from('<I', d, 0x3C)[0]
    struct.pack_into('<I', d, pe + 8, policy['timestamp'])
    nsec, = struct.unpack_from('<H', d, pe + 6)
    optsz, = struct.unpack_from('<H', d, pe + 20)
    export_rva, = struct.unpack_from('<I', d, pe + 24 + 96)
    for i in range(nsec):
        o = pe + 24 + optsz + 40 * i
        vs, va, rs, rp = struct.unpack_from('<IIII', d, o + 8)
        if export_rva and va <= export_rva < va + max(vs, rs):
            struct.pack_into('<I', d, rp + export_rva - va + 4, policy['timestamp'])
    if 'rsds_guid_hex' in policy:
        return stamp_module().apply_policy(d, policy)
    return bytes(d)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--module', required=True)
    ap.add_argument('--vc7', required=True, help='Visual C++ .NET 2003 Vc7 folder (13.10.3077)')
    ap.add_argument('--dxsdk-summer2004', help='DirectX 9.0 SDK Summer 2004 folder with Include/ and Lib/ (shader, xmodel)')
    ap.add_argument('--dxsdk-dec2004', help='DirectX 9.0c SDK December 2004 folder with Include/ (light, material)')
    ap.add_argument('--nvdds', help='NVIDIA DDS Utilities 7.83 LIBS folder with inc/ (light, material)')
    ap.add_argument('--sdk', help='Platform SDK folder with include/ and lib/ (see build/README.md; default <vc7>/PlatformSDK)')
    ap.add_argument('--out', help='output directory (default: build/out/<module>)')
    ap.add_argument('--identical', action='store_true', help='write <module>_identical.dll with the original link timestamp')
    ap.add_argument('--original', help='optional original DLL for a byte/section report when the result differs')
    ap.add_argument('--strict', action='store_true')
    ap.add_argument('--link-only', action='store_true')
    ap.add_argument('--only', nargs='*', help='recompile only these objects (others reused from the output dir if present)')
    args = ap.parse_args()

    if args.module == 'all':
        rest = [a for a in sys.argv[1:] if a != 'all' and a != '--module']
        bad = [m for m in sorted(p.stem for p in (HERE / 'sources').glob('*.json'))
               if subprocess.run([sys.executable, '-I', str(Path(__file__).resolve()), '--module', m, *rest]).returncode]
        print('ALL IDENTICAL' if not bad else 'NOT IDENTICAL: ' + ', '.join(bad))
        return 1 if bad else 0
    man = json.loads((HERE / 'sources' / (args.module + '.json')).read_text(encoding='utf-8'))
    vc7 = Path(args.vc7).resolve()
    sdk = Path(args.sdk).resolve() if args.sdk else vc7 / 'PlatformSDK'
    PLACES.update(sdk=sdk, dxsdk_summer2004=args.dxsdk_summer2004 and Path(args.dxsdk_summer2004).resolve(),
                  dxsdk_dec2004=args.dxsdk_dec2004 and Path(args.dxsdk_dec2004).resolve(), nvdds=args.nvdds and Path(args.nvdds).resolve())
    out = Path(args.out).resolve() if args.out else HERE / 'out' / args.module
    out.mkdir(parents=True, exist_ok=True)
    bad = [r for r in EXPECTED if not (vc7 / r).is_file() or sha256(vc7 / r) != EXPECTED[r]]
    if bad:
        print('WARNING: toolchain files differ from the verified Visual C++ 7.1 install:', ', '.join(bad))
        if args.strict:
            raise SystemExit('--strict: toolchain mismatch')
    env = tool_env(vc7)
    if not args.link_only:
        try:
            compile_all(man, vc7, sdk, out, env, args.only)
        finally:
            unstage_root()
    dll = link_all(man, vc7, sdk, out, env)
    result = dll
    if args.identical:
        result = out / (args.module + '_identical.dll')
        result.write_bytes(stamp(dll.read_bytes(), man['stamp']))
    digest = sha256(result)
    orig = Path(args.original) if args.original else None
    print('sha256  ', digest)
    print('original', man['original_sha256'])
    if digest == man['original_sha256']:
        print('RESULT: IDENTICAL to the original %s.dll' % args.module)
        return 0
    print('RESULT: differs from the original')
    if orig is not None and orig.is_file():
        rep = report(result, orig)
        (out / 'diff_report.txt').write_text(rep + '\n', encoding='utf-8')
        print(rep)
    return 1


if __name__ == '__main__':
    sys.exit(main())
