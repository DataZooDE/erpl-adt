"""Per-user exclusion for SAP suites that mutate shared integration fixtures.

The lock file deliberately survives its holder. Kernel locks release on process
exit; deleting the inode would let another process lock a different file.
"""
import errno
import os
from pathlib import Path
import stat


class LiveSuiteLock:
    def __init__(self, path):
        self.path = Path(path)
        self._descriptor = None

    def acquire(self):
        if self._descriptor is not None:
            raise RuntimeError('Live suite lock is already held')
        self.path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
        if self.path.is_symlink():
            raise RuntimeError('Live suite lock must not be a symbolic link')
        flags = os.O_CREAT | os.O_RDWR | getattr(os, 'O_NOFOLLOW', 0)
        descriptor = os.open(self.path, flags, 0o600)
        try:
            if not stat.S_ISREG(os.fstat(descriptor).st_mode):
                raise RuntimeError('Live suite lock must be a regular file')
            if os.name == 'nt':
                import msvcrt
                os.lseek(descriptor, 0, os.SEEK_SET)
                try:
                    msvcrt.locking(descriptor, msvcrt.LK_NBLCK, 1)
                except OSError as error:
                    if error.errno not in (errno.EACCES, errno.EAGAIN, errno.EDEADLK):
                        raise
                    return False
            else:
                import fcntl
                try:
                    fcntl.flock(descriptor, fcntl.LOCK_EX | fcntl.LOCK_NB)
                except BlockingIOError:
                    return False
            self._descriptor = descriptor
            descriptor = None
            return True
        finally:
            if descriptor is not None:
                os.close(descriptor)

    def close(self):
        if self._descriptor is not None:
            descriptor, self._descriptor = self._descriptor, None
            try:
                if os.name == 'nt':
                    import msvcrt
                    os.lseek(descriptor, 0, os.SEEK_SET)
                    msvcrt.locking(descriptor, msvcrt.LK_UNLCK, 1)
            finally:
                os.close(descriptor)
