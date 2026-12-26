"""Bound the memory and running time of a single reference player.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
import subprocess
from threading import Event, Timer


def run_player(command, env, limit=8 * 1024 * 1024, timeout=600):
    """The native checker writes summaries to stderr. Stop a runaway trace.

    A Python timeout alone would still let a repetitive failure fill memory
    before it fired. Only this child is stopped. Include its earliest error
    and latest output to keep the failing path identifiable.
    """
    expired = Event()
    with subprocess.Popen(command, env=env, stdin=subprocess.DEVNULL,
                          stdout=subprocess.DEVNULL, stderr=subprocess.PIPE) as child:
        def stop():
            expired.set()
            child.kill()

        alarm = Timer(timeout, stop)
        alarm.daemon = True
        alarm.start()
        try:
            data = child.stderr.read(limit + 1)
            overflow = len(data) > limit
            if overflow:
                child.kill()
            status = child.wait()
        finally:
            alarm.cancel()
            if child.poll() is None:
                child.kill()
            alarm.join()

    if overflow or expired.is_set():
        error = f"over {limit} diagnostic bytes" if overflow else f"exceeded {timeout} seconds"
        head = data[:1800].decode("utf-8", "replace")
        tail = data[-640:].decode("utf-8", "replace") if len(data) > 1800 else ""
        raise RuntimeError(f"Reference player {error}. Stopped this run.\n{head}\n{tail}")
    return subprocess.CompletedProcess(command, status, stderr=data)
