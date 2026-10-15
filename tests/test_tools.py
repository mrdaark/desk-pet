import importlib.util
import os
from pathlib import Path
import sys
import subprocess
import tempfile
import time
import signal
import unittest

TOOLS = Path(__file__).resolve().parents[1] / 'tools'
sys.path.insert(0, str(TOOLS))

class Publisher:
    def __init__(self, fail=False): self.events=[]; self.fail=fail
    def task(self, **data):
        self.events.append(data)
        if self.fail: raise OSError('offline')

class CommandTests(unittest.TestCase):
    def module(self):
        spec=importlib.util.spec_from_file_location('run_task', TOOLS/'run_task.py')
        module=importlib.util.module_from_spec(spec); spec.loader.exec_module(module); return module
    def test_success_and_failure_keep_exit_code(self):
        run=self.module().run_command
        for expected in (0,7):
            pub=Publisher()
            self.assertEqual(run([sys.executable,'-c',f'import sys;sys.exit({expected})'],pub,title='test'),expected)
            self.assertEqual(pub.events[0]['state'],'working')
            self.assertEqual(pub.events[-1]['state'],'done' if expected==0 else 'error')
            self.assertEqual(len({e['id'] for e in pub.events}),1)
            self.assertEqual(sum(e['state'] in ('done','error') for e in pub.events),1)
    def test_missing_command_is_127(self):
        pub=Publisher();self.assertEqual(self.module().run_command(['/does-not-exist'],pub,title='missing'),127)
        self.assertEqual(pub.events[-1]['state'],'error')
    def test_mqtt_failure_does_not_change_process_result(self):
        self.assertEqual(self.module().run_command([sys.executable,'-c','pass'],Publisher(True),title='test'),0)
    def test_arguments_are_not_shell_code(self):
        marker=Path('/tmp/deskpet-shell-test')
        marker.unlink(missing_ok=True)
        cmd=[sys.executable,'-c','import sys;assert sys.argv[1].startswith("$(")','$(touch /tmp/deskpet-shell-test)']
        self.assertEqual(self.module().run_command(cmd,Publisher(),title='test'),0)
        self.assertFalse(marker.exists())
    def test_heartbeat_during_process(self):
        pub=Publisher();self.assertEqual(self.module().run_command([sys.executable,'-c','import time;time.sleep(.12)'],pub,title='test',heartbeat=.03),0)
        self.assertGreaterEqual(sum(e['state']=='working' for e in pub.events),2)

    @unittest.skipUnless(os.name == 'posix', 'POSIX process groups')
    def test_ctrl_c_stops_command_group_and_returns_130(self):
        with tempfile.TemporaryDirectory() as tmp:
            ready=Path(tmp)/'ready'
            child='from pathlib import Path;import time;Path('+repr(str(ready))+').write_text("ready");time.sleep(20)'
            proc=subprocess.Popen([sys.executable,str(TOOLS/'run_task.py'),'--',sys.executable,'-c',child],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
            try:
                deadline=time.monotonic()+5
                while not ready.exists() and time.monotonic()<deadline:
                    if proc.poll() is not None: self.fail('wrapper exited before child started')
                    time.sleep(.01)
                self.assertTrue(ready.exists())
                proc.send_signal(signal.SIGINT)
                self.assertEqual(proc.wait(timeout=8),130)
            finally:
                if proc.poll() is None: proc.kill();proc.wait()

if __name__=='__main__': unittest.main()
