"""Forward local Codex lifecycle hooks to Desk Pet; never block the session."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import sqlite3
import sys
import time

CONFIG_KEYS = {'PET_MQTT_URI', 'PET_DEVICE_ID', 'PET_MQTT_USER',
               'PET_MQTT_PASSWORD', 'PET_MQTT_CA'}
QUESTION_TOOLS = {'request_user_input', 'functions.request_user_input'}


def clean(value, limit):
    text = value if isinstance(value, str) else ''
    text = re.sub(r'\x1b\[[0-?]*[ -/]*[@-~]', '', text)
    return ' '.join(''.join(c for c in text if c.isprintable() or c.isspace()).split())[:limit]


def digest(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True, ensure_ascii=True).encode()).hexdigest()[:40]


def load_config(path):
    values = json.loads(path.read_text())
    if not isinstance(values, dict) or set(values) - CONFIG_KEYS:
        raise ValueError('Unsupported configuration keys')
    if not values.get('PET_MQTT_URI') or any(not isinstance(v, str) for v in values.values()):
        raise ValueError('MQTT configuration must contain string values and PET_MQTT_URI')
    return values


def handle(event, publisher, state_path, *, permission_notices=False):
    name = event.get('hook_event_name')
    tool = event.get('tool_name')
    # This hook precedes the final decision; it is not proof of a visible prompt.
    if name == 'PermissionRequest' and not permission_notices:
        return
    question = tool in QUESTION_TOOLS
    if name == 'PreToolUse' and not question:
        return
    if name not in ('UserPromptSubmit', 'PreToolUse', 'PostToolUse',
                    'PermissionRequest', 'Stop', 'Interrupt'):
        return
    project = clean(Path(event.get('cwd') or '.').name, 40) or 'Codex'
    identity = [event.get('session_id'), event.get('turn_id')]
    # Include the payload as a fallback when older clients omit turn/tool ids.
    event_id = 'codex:' + digest(event)
    task_id = 'codex:' + digest(identity)
    title = clean('Codex: ' + project, 64)
    state, notice = 'working', None
    if name in ('PreToolUse', 'PermissionRequest'):
        state = 'waiting'
        args = event.get('tool_input')
        args = args if isinstance(args, dict) else {}
        if name == 'PermissionRequest':
            label = 'Нужно подтверждение'
            message = clean(args.get('description'), 256) or 'Codex ждёт разрешения на действие'
        else:
            label = 'Ждёт ответа'
            questions = args.get('questions')
            questions = questions if isinstance(questions, list) else []
            message = clean(' '.join(q.get('question', '') for q in questions
                                    if isinstance(q, dict) and isinstance(q.get('question'), str)), 256)
            message = message or 'Открой сессию Codex и ответь на вопрос'
        notice = dict(type='alert', title=clean(label + ': ' + project, 64), message=message)
    elif name == 'Stop':
        state = 'idle'
        notice = dict(type='info', title=clean('Есть ответ: ' + project, 64),
                      message=clean(event.get('last_assistant_message'), 256) or 'Открой сессию Codex')
    elif name == 'Interrupt':
        state = 'idle'
    state_path = Path(state_path)
    state_path.parent.mkdir(parents=True, exist_ok=True, mode=0o700)
    with sqlite3.connect(state_path, timeout=8) as db:
        db.execute('CREATE TABLE IF NOT EXISTS sent (id TEXT PRIMARY KEY, at REAL NOT NULL)')
        db.execute('CREATE TABLE IF NOT EXISTS pending (task TEXT, tool TEXT, at REAL, PRIMARY KEY (task, tool))')
        # Serialize competing CLI/app processes. Record only successful sends.
        db.execute('BEGIN IMMEDIATE')
        now = time.time()
        db.execute('DELETE FROM sent WHERE at < ?', (now - 86400,))
        db.execute('DELETE FROM pending WHERE at < ?', (now - 86400,))
        if name == 'PostToolUse' and not question:
            if not db.execute('SELECT 1 FROM pending WHERE task = ? AND tool = ?',
                              (task_id, tool)).fetchone():
                return
        if db.execute('SELECT 1 FROM sent WHERE id = ?', (event_id,)).fetchone():
            return
        publisher.send('task', dict(id=task_id, state=state, title=title))
        if notice:
            publisher.send('event', dict(id=event_id, ttl_seconds=300, **notice))
        db.execute('INSERT INTO sent VALUES (?, ?)', (event_id, now))
        if name == 'PermissionRequest':
            db.execute('INSERT OR REPLACE INTO pending VALUES (?, ?, ?)', (task_id, tool, now))
        elif name == 'PostToolUse':
            db.execute('DELETE FROM pending WHERE task = ? AND tool = ?', (task_id, tool))
        elif name in ('Stop', 'Interrupt', 'UserPromptSubmit'):
            db.execute('DELETE FROM pending WHERE task = ?', (task_id,))


class LazyPublisher:
    """Unrelated tool completions and duplicate events do not connect to MQTT."""
    def __init__(self, trace=lambda *a, **kw: None):
        self.client = None
        self.trace = trace

    def send(self, topic, data):
        if self.client is None:
            from mqtt_bus import Publisher
            self.trace('mqtt_connect_start')
            self.client = Publisher()
            self.trace('mqtt_connect_finished')
        self.trace('mqtt_publish_start', topic=topic, id=data.get('id'))
        self.client.send(topic, data)
        self.trace('mqtt_published', topic=topic, id=data.get('id'))

    def close(self):
        if self.client is not None:
            self.client.close()


def main(argv=None, *, stdin=None, default_config=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--permission-notices', action='store_true',
                        help='Opt in to permission-attempt alerts; these may be auto-resolved without a visible prompt')
    parser.add_argument('--trace', type=Path, help='Append timing metadata to this JSONL file')
    parser.add_argument('--config', type=Path,
                        default=default_config or Path.home() / '.config/desk-pet/codex.json')
    parser.add_argument('--state', type=Path,
                        default=Path.home() / '.cache/desk-pet/codex.sqlite3')
    args = parser.parse_args(argv)
    started = time.monotonic()
    run_id = f'{os.getpid()}-{time.time_ns()}'
    def trace(stage, **fields):
        if args.trace is None:
            return
        try:
            args.trace.parent.mkdir(parents=True, exist_ok=True, mode=0o700)
            row = dict(at=time.time(), elapsed_ms=round((time.monotonic()-started)*1000, 2),
                       run_id=run_id, stage=stage, **fields)
            with args.trace.open('a') as stream:
                stream.write(json.dumps(row, ensure_ascii=True) + '\n')
        except Exception:
            pass
    publisher = None
    try:
        raw = (stdin or sys.stdin).read(1048577)
        if len(raw) > 1048576:
            raise ValueError('Hook payload too large')
        event = json.loads(raw)
        if not isinstance(event, dict):
            raise ValueError('Hook payload must be an object')
        trace('hook_received', event=clean(event.get('hook_event_name'), 40),
              tool=clean(event.get('tool_name'), 80))
        os.environ.update(load_config(args.config))
        publisher = LazyPublisher(trace)
        trace('dispatch_start')
        if event.get('hook_event_name') == 'PermissionRequest' and not args.permission_notices:
            trace('permission_notice_suppressed', reason='prompt_visibility_unknown')
        handle(event, publisher, args.state, permission_notices=args.permission_notices)
    except Exception as exc:
        # Do not print payloads, broker credentials, or exception messages.
        trace('hook_error', error=type(exc).__name__)
        print(f'desk-pet: hook unavailable ({type(exc).__name__})', file=sys.stderr)
    finally:
        if publisher:
            try:
                publisher.close()
            except Exception:
                pass
    trace('hook_finished')
    # Stop requires JSON; empty object preserves normal Codex behavior.
    print('{}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
