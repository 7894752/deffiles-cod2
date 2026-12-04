r"""Guarded temporary directory junctions for compiles that need an absolute original include directory.

material.dll spells the headers of its converter directory as 'e:\trees\cod2src\converters\material\parse.h' in its
assert strings (__FILE__ = include directory + name). The September 2005 build passed that directory with /I, so our
compiles must pass the same spelling and the path must resolve to src/deffiles/material while cl runs.

Rules:
* the junction exists ONLY while the module's cl runs: created with 'mklink /J' (no administrator rights) right before,
  removed in a finally block right after (os.rmdir removes the link itself, never the directory behind it);
* missing parent folders of the link are created for the compile and removed again afterwards (os.rmdir: only when they
  are still empty);
* anything already present at a link path that is not a junction to the expected target (a folder, a file, a link to
  somewhere else) is REFUSED: never deleted, renamed or overwritten. A junction to the expected target (left behind by an
  interrupted run) is reused and removed at the end;
* a drive that does not exist is refused (use `subst E: <folder>` for the duration of the build, see build/README.md);
* one lock file serialises all compiles that use links, so one run never removes a link another run compiles through.

Standard library only.
"""
from __future__ import annotations

import contextlib
import importlib.util
import os
import subprocess
import time
from pathlib import Path

CREATE_NO_WINDOW = 0x08000000 if os.name == 'nt' else 0
LOCK = Path(__file__).resolve().parents[1] / 'compile_links.lock'   # build/compile_links.lock


def _norm(p):
    s = str(p)
    for prefix in ('\\\\?\\', '\\??\\'):
        if s.startswith(prefix):
            s = s[len(prefix):]
    return os.path.normcase(os.path.normpath(s))


def junction_target(path):
    """Target of a junction/symlink at path, or None when path is not a link."""
    try:
        return os.readlink(str(path))
    except (OSError, ValueError):
        return None


@contextlib.contextmanager
def _lock(path, timeout=600, stale=1800):
    start = time.time()
    while True:
        try:
            fd = os.open(str(path), os.O_CREAT | os.O_EXCL | os.O_WRONLY)
            os.write(fd, str(os.getpid()).encode())
            os.close(fd)
            break
        except FileExistsError:
            try:
                if time.time() - path.stat().st_mtime > stale:
                    path.unlink()
                    continue
            except FileNotFoundError:
                continue
            if time.time() - start > timeout:
                raise SystemExit('timed out waiting for %s' % path)
            time.sleep(0.5)
    try:
        yield
    finally:
        with contextlib.suppress(FileNotFoundError):
            path.unlink()


@contextlib.contextmanager
def compile_links(links, lock=LOCK):
    """links: {absolute link path: existing target directory}. Holds every link for the duration of the with-block."""
    if not links:
        yield
        return
    with _lock(lock):
        # On some workstations a historical parent is a junction into another project.
        # Provide the include path to cl in its own DOS device map on those hosts.
        if any(Path(p).parent.resolve() != Path(p).parent for p in links):
            for link, target in links.items():
                if os.path.lexists(link) and _norm(junction_target(link) or '') != _norm(Path(target).resolve()):
                    raise SystemExit('REFUSED: conflicting directory at %s' % link)
            spec = importlib.util.spec_from_file_location('private_compile_drive', Path(__file__).with_name('private_compile_drive.py'))
            private = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(private)
            with private.private_drive(links, LOCK.parent.parent, LOCK.parent):
                yield
            return
        made = []   # ('dir' | 'link', path) in creation order; removed in reverse
        try:
            for link, target in links.items():
                link, target = Path(link), Path(target).resolve()
                if not target.is_dir():
                    raise SystemExit('link target %s does not exist' % target)
                if os.path.lexists(str(link)):
                    cur = junction_target(link)
                    if cur is None or _norm(cur) != _norm(target):
                        raise SystemExit('REFUSED: %s already exists and is not the build junction to %s (found %s). '
                                         'It is left untouched; move it away first.'
                                         % (link, target, repr(cur) if cur is not None else 'a real file or folder'))
                    made.append(('link', link))   # our own junction from an interrupted run: reuse, remove afterwards
                    continue
                if not os.path.isdir(link.anchor):
                    raise SystemExit('drive %s does not exist: map it for the build (e.g. subst %s <folder>)'
                                     % (link.drive or link.anchor, link.drive or link.anchor))
                missing = []
                p = link.parent
                while not os.path.lexists(str(p)):
                    missing.append(p)
                    p = p.parent
                if not os.path.isdir(str(p)):
                    raise SystemExit('REFUSED: %s is not a folder' % p)
                for d in reversed(missing):
                    os.mkdir(str(d))
                    made.append(('dir', d))
                r = subprocess.run(['cmd', '/c', 'mklink', '/J', str(link), str(target)], capture_output=True,
                                   creationflags=CREATE_NO_WINDOW)
                if r.returncode or _norm(junction_target(link) or '') != _norm(target):
                    raise SystemExit('could not create the junction %s -> %s: %s'
                                     % (link, target, (r.stdout + r.stderr).decode('mbcs', 'replace')))
                made.append(('link', link))
            yield
        finally:
            for kind, p in reversed(made):
                with contextlib.suppress(OSError):
                    if kind == 'link':
                        if _norm(junction_target(p) or '') == _norm(links_target(links, p)):
                            os.rmdir(str(p))   # removes the junction only; the directory behind it is untouched
                    else:
                        os.rmdir(str(p))       # only succeeds while the folder is still empty


def links_target(links, link):
    for k, v in links.items():
        if _norm(k) == _norm(link):
            return Path(v).resolve()
    return None
