"""Windows acceptance-only launcher for a disposable network logon session.

Uses LOGON_NETCREDENTIALS_ONLY, never changes the interactive user's credentials
or loads a profile. No command-line password, shell, prompt or persistent secret.
The caller owns the Python password string; clearing the API buffer is not a claim
that Python memory can be securely erased. Child programs must write their scoped
boolean/fingerprint reports to the caller's private test directory.
"""
import ctypes
from ctypes import wintypes
import math
from pathlib import Path
import subprocess
import sys


def run_netonly(command, user, realm, password, *, cwd, environment, timeout):
    """Run an explicit executable in a new logon session; kill its tree on exit.

    This API does not authenticate the supplied identity. Only the subsequent
    Kerberos exchange proves that it works. Return the child's actual exit code.
    """
    def text(value):
        return isinstance(value, str) and bool(value) and '\0' not in value

    if (not isinstance(command, (list, tuple)) or not command or
            any(not isinstance(arg, str) or '\0' in arg for arg in command) or
            not text(command[0]) or not Path(command[0]).is_absolute() or
            not text(user) or not text(password) or
            (realm is not None and (not text(realm) or '@' in user)) or (realm is None and '@' not in user)):
        raise ValueError('Provide an absolute executable and valid disposable logon identity')
    if (isinstance(timeout, bool) or not isinstance(timeout, (int, float)) or
            not math.isfinite(timeout) or not 0 < timeout <= 600):
        raise ValueError('Timeout must be finite and between zero and 600 seconds')
    if not isinstance(environment, dict) or not environment:
        raise ValueError('Provide an explicit child environment')
    keys = set()
    for key, value in environment.items():
        if (not text(key) or '=' in key or not isinstance(value, str) or '\0' in value or
                key.casefold() in keys):
            raise ValueError('Child environment contains invalid or duplicate Windows keys')
        keys.add(key.casefold())
    command_line = subprocess.list2cmdline(command)
    if len(command_line.encode('utf-16-le')) // 2 >= 1024:
        raise ValueError('Network logon command exceeds the Windows API limit')
    if not Path(cwd).is_dir() or not Path(command[0]).is_file():
        raise ValueError('Executable or working directory is unavailable')
    if sys.platform != 'win32':
        raise OSError('Network logon acceptance requires native Windows')

    class StartupInfo(ctypes.Structure):
        _fields_ = [('cb', wintypes.DWORD), ('reserved', wintypes.LPWSTR),
                    ('desktop', wintypes.LPWSTR), ('title', wintypes.LPWSTR),
                    *[(name, wintypes.DWORD) for name in
                      ('x', 'y', 'x_size', 'y_size', 'x_chars', 'y_chars', 'fill', 'flags')],
                    ('show', wintypes.WORD), ('reserved_size', wintypes.WORD),
                    ('reserved_bytes', ctypes.POINTER(wintypes.BYTE)),
                    ('stdin', wintypes.HANDLE), ('stdout', wintypes.HANDLE), ('stderr', wintypes.HANDLE)]

    class ProcessInfo(ctypes.Structure):
        _fields_ = [('process', wintypes.HANDLE), ('thread', wintypes.HANDLE),
                    ('pid', wintypes.DWORD), ('tid', wintypes.DWORD)]

    class BasicLimits(ctypes.Structure):
        _fields_ = [('process_time', ctypes.c_longlong), ('job_time', ctypes.c_longlong),
                    ('flags', wintypes.DWORD), ('min_working_set', ctypes.c_size_t),
                    ('max_working_set', ctypes.c_size_t), ('active_processes', wintypes.DWORD),
                    ('affinity', ctypes.c_size_t), ('priority', wintypes.DWORD),
                    ('scheduling', wintypes.DWORD)]

    class IoCounters(ctypes.Structure):
        _fields_ = [(name, ctypes.c_ulonglong) for name in
                    ('reads', 'writes', 'other', 'read_bytes', 'write_bytes', 'other_bytes')]

    class ExtendedLimits(ctypes.Structure):
        _fields_ = [('basic', BasicLimits), ('io', IoCounters),
                    *[(name, ctypes.c_size_t) for name in
                      ('process_memory', 'job_memory', 'peak_process_memory', 'peak_job_memory')]]

    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    advapi = ctypes.WinDLL('advapi32', use_last_error=True)

    def api(library, name, args, result=wintypes.BOOL):
        function = getattr(library, name)
        function.argtypes, function.restype = args, result
        return function

    create_job = api(kernel, 'CreateJobObjectW', [ctypes.c_void_p, wintypes.LPCWSTR], wintypes.HANDLE)
    set_job = api(kernel, 'SetInformationJobObject',
                  [wintypes.HANDLE, ctypes.c_int, ctypes.c_void_p, wintypes.DWORD])
    assign = api(kernel, 'AssignProcessToJobObject', [wintypes.HANDLE, wintypes.HANDLE])
    close = api(kernel, 'CloseHandle', [wintypes.HANDLE])
    resume = api(kernel, 'ResumeThread', [wintypes.HANDLE], wintypes.DWORD)
    wait = api(kernel, 'WaitForSingleObject', [wintypes.HANDLE, wintypes.DWORD], wintypes.DWORD)
    terminate = api(kernel, 'TerminateProcess', [wintypes.HANDLE, wintypes.UINT])
    exit_code = api(kernel, 'GetExitCodeProcess', [wintypes.HANDLE, ctypes.POINTER(wintypes.DWORD)])
    create = api(advapi, 'CreateProcessWithLogonW',
        [wintypes.LPCWSTR, wintypes.LPCWSTR, wintypes.LPCWSTR, wintypes.DWORD,
         wintypes.LPCWSTR, wintypes.LPWSTR, wintypes.DWORD, ctypes.c_void_p,
         wintypes.LPCWSTR, ctypes.POINTER(StartupInfo), ctypes.POINTER(ProcessInfo)])

    def check(ok, operation):
        if not ok:
            # Never include arguments, credentials or provider-generated messages.
            raise OSError(f'Windows test {operation} failed (code {ctypes.get_last_error()})')

    job = create_job(None, None)
    check(job, 'job creation')
    process = ProcessInfo()
    assigned = False
    try:
        limits = ExtendedLimits()
        limits.basic.flags = 0x2000  # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
        check(set_job(job, 9, ctypes.byref(limits), ctypes.sizeof(limits)), 'job limits')
        startup = StartupInfo()
        startup.cb = ctypes.sizeof(startup)
        environment_block = ctypes.create_unicode_buffer(''.join(
            key + '=' + value + '\0' for key, value in sorted(environment.items(), key=lambda item: item[0].upper())) + '\0')
        secret = ctypes.create_unicode_buffer(password)
        try:
            # Start suspended, assign the job, then resume: descendants cannot
            # escape in the interval between process creation and assignment.
            # This API forces a new console; CREATE_NO_WINDOW would be ignored.
            check(create(user, realm, secret, 2, command[0],
                         ctypes.create_unicode_buffer(command_line), 0x00000404,
                         environment_block, str(Path(cwd).resolve()),
                         ctypes.byref(startup), ctypes.byref(process)), 'network logon process creation')
        finally:
            ctypes.memset(ctypes.addressof(secret), 0, ctypes.sizeof(secret))
        check(assign(job, process.process), 'job assignment')
        assigned = True
        check(resume(process.thread) != 0xFFFFFFFF, 'process resume')
        status = wait(process.process, math.ceil(timeout * 1000))
        if status == 258:
            raise TimeoutError('Windows network logon acceptance timed out')
        check(status == 0, 'process wait')
        result = wintypes.DWORD()
        check(exit_code(process.process, ctypes.byref(result)), 'process exit code')
        return result.value
    finally:
        if process.process and not assigned:
            terminate(process.process, 1)
        # Closing the job terminates all assigned descendants, including any
        # left by an otherwise successful child. Handles are never inheritable.
        close(job)
        if process.process:
            wait(process.process, 5000)
            close(process.process)
        if process.thread:
            close(process.thread)
