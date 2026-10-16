import contextlib
import importlib.util
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parents[1] / 'tools'
sys.path.insert(0, str(TOOLS))


class Publisher:
    def __init__(self, fail=False):
        self.messages = []
        self.fail = fail

    def send(self, topic, data):
        if self.fail:
            raise OSError('offline password=secret')
        self.messages.append((topic, data))


class CodexHookTests(unittest.TestCase):
    def setUp(self):
        self.assertTrue((TOOLS / 'codex_hook.py').exists(), 'Codex hook handler must exist')
        spec = importlib.util.spec_from_file_location('codex_hook', TOOLS / 'codex_hook.py')
        self.module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.module)
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.state = Path(self.tmp.name) / 'state.sqlite3'
        self.pub = Publisher()

    def event(self, name, **extra):
        return dict(dict(hook_event_name=name, session_id='session-1', turn_id='turn-1',
                         cwd='/Users/test/my-project'), **extra)

    def handle(self, event, pub=None, **options):
        return self.module.handle(event, pub or self.pub, self.state, **options)

    def test_working_waiting_resume_and_response(self):
        self.handle(self.event('UserPromptSubmit'))
        self.assertEqual(self.pub.messages[-1][1].get('state'), 'working')
        question = dict(tool_name='request_user_input', tool_use_id='q1',
                        tool_input={'questions': [{'question': 'Какой вариант?'}]})
        self.handle(self.event('PreToolUse', **question))
        self.assertEqual(self.pub.messages[-2][1]['state'], 'waiting')
        self.assertIn('Какой вариант?', self.pub.messages[-1][1]['message'])
        self.handle(self.event('PostToolUse', **question))
        self.assertEqual(self.pub.messages[-1][1].get('state'), 'working')
        self.handle(self.event('Stop', last_assistant_message='Готово: тесты прошли'))
        self.assertEqual(self.pub.messages[-2][1]['state'], 'idle')
        self.assertEqual(self.pub.messages[-1][1]['type'], 'info')
        self.assertIn('Есть ответ', self.pub.messages[-1][1]['title'])
        self.assertIn('my-project', self.pub.messages[-1][1]['title'])

    def test_permission_hook_alone_does_not_claim_user_is_waiting(self):
        for mode in ('default', 'acceptEdits', 'bypassPermissions'):
            self.handle(self.event('PermissionRequest', tool_name='Bash',
                                   permission_mode=mode))
        self.assertEqual(self.pub.messages, [])
        self.handle(self.event('PostToolUse', tool_name='Bash'))
        self.assertEqual(self.pub.messages, [])

    def test_permission_notice_never_decides_approval(self):
        result = self.handle(self.event('PermissionRequest', tool_name='Bash',
                                       tool_input={'description': 'Запустить тесты'}), permission_notices=True)
        self.assertIsNone(result)
        self.assertEqual(self.pub.messages[-1][1]['type'], 'alert')
        self.assertIn('Запустить тесты', self.pub.messages[-1][1]['message'])

    def test_approved_tool_returns_to_working_without_observing_unrelated_tools(self):
        self.handle(self.event('PostToolUse', tool_name='Bash'))
        self.assertEqual(self.pub.messages, [])
        self.handle(self.event('PermissionRequest', tool_name='Bash'), permission_notices=True)
        count = len(self.pub.messages)
        self.handle(self.event('PostToolUse', tool_name='apply_patch'))
        self.assertEqual(len(self.pub.messages), count)
        self.handle(self.event('PostToolUse', tool_name='Bash'))
        self.assertEqual(self.pub.messages[-1][1].get('state'), 'working')
        self.assertEqual(len(self.pub.messages), count + 1)

    def test_duplicate_across_handler_runs_and_distinct_sessions(self):
        event = self.event('Stop', last_assistant_message='Ответ')
        self.handle(event)
        count = len(self.pub.messages)
        self.handle(event)
        self.assertEqual(len(self.pub.messages), count)
        self.handle(dict(event, session_id='session-2'))
        self.assertGreater(len(self.pub.messages), count)

    def test_failed_publish_is_retryable(self):
        event = self.event('Stop')
        with self.assertRaises(OSError):
            self.handle(event, Publisher(fail=True))
        self.handle(event)
        self.assertEqual(self.pub.messages[-1][0], 'event')

    def test_unknown_tools_interrupt_and_protocol_limits(self):
        self.handle(self.event('PreToolUse', tool_name='Bash'))
        self.assertEqual(self.pub.messages, [])
        self.handle(self.event('Interrupt'))
        self.assertEqual([d['state'] for t, d in self.pub.messages], ['idle'])
        self.handle(self.event('Stop', cwd='/tmp/' + 'я' * 200,
                               last_assistant_message='\x00\x1b[31m' + '🙂' * 500))
        for topic, data in self.pub.messages:
            self.assertLessEqual(len(data['id']), 64)
            self.assertLessEqual(len(data['title']), 64)
            self.assertNotIn('\x00', json.dumps(data, ensure_ascii=False).replace('\\u0000', '\x00'))
            self.assertLessEqual(len(json.dumps(data, ensure_ascii=False).encode()), 2048)
            if topic == 'event':
                self.assertLessEqual(len(data['message']), 256)

    def test_main_fails_open_with_valid_hook_output_and_no_secrets(self):
        for raw in ('not-json', json.dumps(self.event('Stop'))):
            out, err = io.StringIO(), io.StringIO()
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                code = self.module.main([], stdin=io.StringIO(raw),
                                        default_config=Path(self.tmp.name) / 'missing.json')
            self.assertEqual(code, 0)
            self.assertEqual(json.loads(out.getvalue()), {})
            self.assertNotIn('secret', err.getvalue())

    def test_main_mqtt_failure_keeps_json_output_and_hides_exception_message(self):
        config = Path(self.tmp.name) / 'config.json'
        config.write_text('{"PET_MQTT_URI":"mqtt://nas:1883"}')
        out, err = io.StringIO(), io.StringIO()
        with patch('mqtt_bus.Publisher', side_effect=OSError('password=secret')), \
                patch.dict('os.environ'), \
                contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            code = self.module.main(['--config', str(config), '--state', str(self.state)],
                                    stdin=io.StringIO(json.dumps(self.event('Stop'))))
        self.assertEqual(code, 0)
        self.assertEqual(json.loads(out.getvalue()), {})
        self.assertIn('OSError', err.getvalue())
        self.assertNotIn('secret', err.getvalue())

    def test_unrelated_tool_does_not_open_mqtt_connection(self):
        config = Path(self.tmp.name) / 'config.json'
        config.write_text('{"PET_MQTT_URI":"mqtt://nas:1883"}')
        out, err = io.StringIO(), io.StringIO()
        with patch('mqtt_bus.Publisher', side_effect=OSError('should not connect')), \
                patch.dict('os.environ'), \
                contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            self.module.main(['--config', str(config), '--state', str(self.state)],
                             stdin=io.StringIO(json.dumps(self.event('PostToolUse', tool_name='Bash'))))
        self.assertEqual(err.getvalue(), '')
        self.assertEqual(json.loads(out.getvalue()), {})

    def test_trace_separates_hook_connect_and_delivery_without_message_or_credentials(self):
        config = Path(self.tmp.name) / 'config.json'
        config.write_text('{"PET_MQTT_URI":"mqtt://nas:1883","PET_MQTT_PASSWORD":"private-password"}')
        trace = Path(self.tmp.name) / 'trace.jsonl'
        with patch('mqtt_bus.Publisher', return_value=self.pub), patch.dict('os.environ'), \
                contextlib.redirect_stdout(io.StringIO()):
            code = self.module.main(['--config', str(config), '--state', str(self.state),
                                     '--trace', str(trace)],
                                    stdin=io.StringIO(json.dumps(self.event('Stop', last_assistant_message='private-answer'))))
        self.assertEqual(code, 0)
        raw = trace.read_text()
        rows = [json.loads(line) for line in raw.splitlines()]
        stages = [r['stage'] for r in rows]
        for required in ('hook_received', 'dispatch_start', 'mqtt_connect_start',
                         'mqtt_connect_finished', 'mqtt_publish_start', 'mqtt_published', 'hook_finished'):
            self.assertIn(required, stages)
        self.assertEqual([r['topic'] for r in rows if r['stage']=='mqtt_published'], ['task', 'event'])
        self.assertTrue(all(r['elapsed_ms'] >= 0 for r in rows))
        self.assertNotIn('private-password', raw)
        self.assertNotIn('private-answer', raw)

    def test_config_is_explicit_and_does_not_need_shell_environment(self):
        config = Path(self.tmp.name) / 'config.json'
        config.write_text(json.dumps({'PET_MQTT_URI': 'mqtt://nas:1883',
                                      'PET_MQTT_USER': 'deskpet', 'PET_MQTT_PASSWORD': 'secret'}))
        values = self.module.load_config(config)
        self.assertEqual(values['PET_MQTT_USER'], 'deskpet')
        config.write_text('{"UNRELATED": "value"}')
        with self.assertRaises(ValueError):
            self.module.load_config(config)


if __name__ == '__main__':
    unittest.main()
