"""Run an argv command and report its lifecycle without changing its result."""
import argparse
import os
import signal
import subprocess
import sys
import uuid


def run_command(command, publisher, *, title, heartbeat=30):
    task_id = uuid.uuid4().hex
    warned = False
    def publish(state):
        nonlocal warned
        try: publisher.task(id=task_id, state=state, title=title[:64])
        except Exception as exc:
            if not warned:
                print(f'desk-pet: notification unavailable ({type(exc).__name__})', file=sys.stderr)
                warned = True
    publish('working')
    proc = None
    try:
        proc = subprocess.Popen(command, start_new_session=(os.name == 'posix'))
        while True:
            try:
                code = proc.wait(timeout=heartbeat)
                break
            except subprocess.TimeoutExpired:
                publish('working')
    except FileNotFoundError:
        code = 127
    except PermissionError:
        code = 126
    except KeyboardInterrupt:
        if proc is not None:
            if os.name == 'posix': os.killpg(proc.pid, signal.SIGINT)
            else: proc.terminate()
            try: proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                if os.name == 'posix': os.killpg(proc.pid, signal.SIGKILL)
                else: proc.kill()
                proc.wait()
        code = 130
    publish('done' if code == 0 else 'error')
    return code if code >= 0 else 128 - code


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--title', default='Задача на компьютере')
    parser.add_argument('command', nargs=argparse.REMAINDER)
    args = parser.parse_args()
    command = args.command[1:] if args.command[:1] == ['--'] else args.command
    if not command: parser.error('Specify a command after --')
    publisher = None
    try:
        from mqtt_bus import Publisher
        publisher = Publisher()
    except Exception as exc:
        print(f'desk-pet: MQTT unavailable ({type(exc).__name__}); running command', file=sys.stderr)
    try:
        return run_command(command, publisher, title=args.title)
    finally:
        if publisher: publisher.close()

if __name__ == '__main__': sys.exit(main())
