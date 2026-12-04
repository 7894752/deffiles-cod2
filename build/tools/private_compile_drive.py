"""Expose historical absolute include paths only to the compiler when a host junction redirects their parent."""
import contextlib
import ctypes as c
from ctypes import wintypes as w
import os
from pathlib import Path
import struct
import tempfile
import uuid

import _winapi
from unittest.mock import patch


class UnicodeString(c.Structure):
    _fields_ = [('length', w.USHORT), ('capacity', w.USHORT), ('buffer', w.LPWSTR)]
    def __init__(self, name):
        super().__init__(2 * len(name), 2 * (len(name) + 1), name)


class ObjectAttributes(c.Structure):
    _fields_ = [('length', w.ULONG), ('root', w.HANDLE), ('name', c.POINTER(UnicodeString)),
                ('flags', w.ULONG), ('security', w.LPVOID), ('quality', w.LPVOID)]
    def __init__(self, name, root=None):
        super().__init__(c.sizeof(self), root, c.pointer(UnicodeString(name)), 64, None, None)


def check(status):
    if status:
        raise OSError('NTSTATUS 0x%08x' % (status & 0xffffffff))


def volume_junction(path, target, volume):
    """Use a volume GUID so the junction resolves even in a process with a private E:."""
    kernel = c.WinDLL('kernel32', use_last_error=True)
    display = volume + str(target)[3:]
    substitute = ('\\??\\' + display[4:]).encode('utf-16le')
    label = display.encode('utf-16le')
    mount = struct.pack('<4H', 0, len(substitute), len(substitute)+2, len(label)) + substitute + b'\0\0' + label + b'\0\0'
    record = struct.pack('<LHH', 0xa0000003, len(mount), 0) + mount
    path.mkdir(parents=True)
    kernel.CreateFileW.restype = w.HANDLE
    handle = kernel.CreateFileW(str(path), 0x40000000, 7, None, 3, 0x02200000, None)
    if handle == w.HANDLE(-1).value:
        raise c.WinError(c.get_last_error())
    try:
        if not kernel.DeviceIoControl(w.HANDLE(handle), 0x900a4, record, len(record), None, 0, c.byref(w.DWORD()), None):
            raise c.WinError(c.get_last_error())
    finally:
        kernel.CloseHandle(w.HANDLE(handle))


@contextlib.contextmanager
def private_drive(links, root, staging):
    kernel = c.WinDLL('kernel32', use_last_error=True)
    nt = c.WinDLL('ntdll')
    volume = c.create_unicode_buffer(256)
    if not kernel.GetVolumeNameForVolumeMountPointW(root.anchor, volume, len(volume)):
        raise c.WinError(c.get_last_error())
    guid = volume.value[4:-1]
    session = w.DWORD()
    if not kernel.ProcessIdToSessionId(os.getpid(), c.byref(session)):
        raise c.WinError(c.get_last_error())
    namespace = r'\Sessions\%d\BaseNamedObjects\cod2-build-%s' % (session.value, uuid.uuid4())
    directory = w.HANDLE()
    check(nt.NtCreateDirectoryObject(c.byref(directory), 0xf000f, c.byref(ObjectAttributes(namespace))))
    with contextlib.ExitStack() as stack:
        stack.callback(kernel.CloseHandle, directory)
        drive = Path(stack.enter_context(tempfile.TemporaryDirectory(dir=staging)))
        for name, target in [(root, root), *links.items()]:
            name, target = Path(name), Path(target).resolve()
            if name.drive.lower() != root.drive.lower() or not target.is_relative_to(root):
                raise ValueError('private include path crosses the workspace volume: %s' % name)
            path = drive / name.relative_to(name.anchor)
            volume_junction(path, target, volume.value)
            stack.callback(os.rmdir, path)
        def install(name, target):
            handle = w.HANDLE()
            check(nt.NtCreateSymbolicLinkObject(c.byref(handle), 0xf0001, c.byref(ObjectAttributes(name, directory)),
                                                c.byref(UnicodeString(target))))
            stack.callback(kernel.CloseHandle, handle)
        # Mirror mounted drives (including subst W:) and the original volume GUID.
        for name in [chr(65+i)+':' for i in range(26)] + [guid]:
            buf = c.create_unicode_buffer(4096)
            if kernel.QueryDosDeviceW(name, buf, len(buf)):
                target=buf.value
                if name.lower() == root.drive.lower():
                    target += str(drive)[2:]
                install(name, target)
        create = _winapi.CreateProcess
        def create_compiler(app, cmd, psa, tsa, inherit, flags, env, cwd, startup):
            process, thread, pid, tid = create(app, cmd, psa, tsa, inherit, flags | 4, env, cwd, startup)
            try:
                check(nt.NtSetInformationProcess(w.HANDLE(process), 23, c.byref(directory), c.sizeof(directory)))
                if kernel.ResumeThread(w.HANDLE(thread)) != 1:
                    raise c.WinError(c.get_last_error())
            except BaseException:
                _winapi.TerminateProcess(process, 1)
                _winapi.CloseHandle(process)
                _winapi.CloseHandle(thread)
                raise
            return process, thread, pid, tid
        with patch.object(_winapi, 'CreateProcess', create_compiler):
            yield

