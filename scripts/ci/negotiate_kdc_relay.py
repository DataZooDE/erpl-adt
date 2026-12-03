"""Bounded loopback-only TCP/UDP relay for the disposable Windows Kerberos kit.

Run with the privilege needed for port 88 only in the temporary test container.
The upstream is always loopback. No credentials or packet contents are logged.
Containers require host networking; ordinary published-port NAT cannot reach a
listener bound to the container's loopback interface.
"""
import argparse
import errno
from contextlib import ExitStack
import json
import select
import socket
import threading
import time


def tcp_exchange(client, upstream_port):
    with client, socket.create_connection(('127.0.0.1', upstream_port), timeout=4) as upstream:
        client.settimeout(4)
        upstream.settimeout(4)
        deadline = time.monotonic() + 30
        remaining = 1024 * 1024
        while remaining > 0 and time.monotonic() < deadline:
            readable, _, _ = select.select([client, upstream], [], [], 4)
            if not readable:
                return
            for source in readable:
                data = source.recv(min(65536, remaining))
                if not data:
                    return
                remaining -= len(data)
                destination = upstream if source is client else client
                destination.sendall(data)


def udp_exchange(listener, data, address, upstream_port):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as upstream:
        upstream.settimeout(4)
        upstream.connect(('127.0.0.1', upstream_port))
        upstream.send(data)
        reply = upstream.recv(65507)
        listener.sendto(reply, address)


def run(listen_port, upstream_port, protocol):
    slots = threading.BoundedSemaphore(8)

    def bounded(operation, *args):
        try:
            operation(*args)
        except OSError:
            pass  # Failed exchange is observed by the client; never print packet data.
        finally:
            slots.release()

    with ExitStack() as stack:
        listeners = []
        tcp = None
        if protocol in ('tcp', 'both'):
            tcp = stack.enter_context(socket.socket(socket.AF_INET, socket.SOCK_STREAM))
            tcp.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            tcp.bind(('127.0.0.1', listen_port))
            tcp.listen(8)
            listeners.append(tcp)
        if protocol in ('udp', 'both'):
            udp = stack.enter_context(socket.socket(socket.AF_INET, socket.SOCK_DGRAM))
            udp.bind(('127.0.0.1', listen_port))
            listeners.append(udp)
        print(json.dumps({'ready': True, 'port': listen_port, 'protocol': protocol}), flush=True)
        while True:
            readable, _, _ = select.select(listeners, [], [], 1)
            for listener in readable:
                if listener is tcp:
                    try:
                        client, _ = listener.accept()
                    except OSError as error:
                        if error.errno in (errno.EMFILE, errno.ENFILE):
                            time.sleep(0.05)
                        elif error.errno not in (errno.ECONNABORTED, errno.ECONNRESET, errno.EINTR,
                                                 errno.EAGAIN, errno.EWOULDBLOCK):
                            raise
                        continue
                    if not slots.acquire(blocking=False):
                        client.close()
                        continue
                    operation, args = tcp_exchange, (client, upstream_port)
                else:
                    try:
                        data, address = listener.recvfrom(65507)
                    except OSError as error:
                        if error.errno in (errno.EMFILE, errno.ENFILE):
                            time.sleep(0.05)
                        elif error.errno not in (errno.ECONNABORTED, errno.ECONNRESET, errno.EINTR,
                                                 errno.EAGAIN, errno.EWOULDBLOCK):
                            raise
                        continue
                    if not slots.acquire(blocking=False):
                        continue
                    operation, args = udp_exchange, (listener, data, address, upstream_port)
                try:
                    threading.Thread(target=bounded, args=(operation, *args), daemon=True).start()
                except RuntimeError:
                    slots.release()
                    if listener is tcp:
                        client.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--listen-port', required=True, type=int)
    parser.add_argument('--upstream-port', required=True, type=int)
    parser.add_argument('--protocol', choices=('tcp', 'udp', 'both'), default='both')
    args = parser.parse_args()
    if not all(1 <= port <= 65535 for port in (args.listen_port, args.upstream_port)):
        parser.error('Ports must be between 1 and 65535')
    if args.listen_port == args.upstream_port:
        parser.error('Listener and upstream must differ')
    try:
        run(args.listen_port, args.upstream_port, args.protocol)
    except OSError:
        parser.exit(1, 'Loopback KDC relay failed\n')
    except KeyboardInterrupt:
        return


if __name__ == '__main__':
    main()
