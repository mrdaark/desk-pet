from http.server import BaseHTTPRequestHandler, HTTPServer
import importlib
from pathlib import Path
import struct
import sys
import tempfile
import threading
import unittest

TOOLS = Path(__file__).resolve().parents[1] / 'tools'
sys.path.insert(0, str(TOOLS))


class OtaUploadTests(unittest.TestCase):
    def test_env_quotes_comments_and_no_shell_execution(self):
        env = importlib.import_module('ota_env')
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/'.env'
            marker = Path(tmp)/'executed'
            token = 'a'*64
            path.write_text(f'export PET_IP="192.168.1.123" # board\nPET_OTA_TOKEN=\'{token}\'\n')
            values = env.load_env(path)
            self.assertEqual(env.get_token(values), token)
            self.assertEqual(env.get_ip(values), '192.168.1.123')
            path.write_text(f'PET_OTA_TOKEN=$(touch {marker})\n')
            with self.assertRaises(ValueError):
                env.get_token(env.load_env(path))
            self.assertFalse(marker.exists())
            path.write_text('PET_IP=192.168.1.1\nPET_IP=192.168.1.2\n')
            with self.assertRaises(ValueError):
                env.load_env(path)

    def test_missing_or_invalid_settings_are_rejected(self):
        env = importlib.import_module('ota_env')
        for values in ({}, {'PET_OTA_TOKEN': 'short'}, {'PET_OTA_TOKEN': 'x'*32+'\n'}):
            with self.assertRaises(ValueError):
                env.get_token(values)
        for value in ('', 'http://192.168.1.1', '1.2.3.999', '192.168.1.1/path'):
            with self.assertRaises(ValueError):
                env.get_ip({'PET_IP': value})

    def test_build_header_uses_same_token_and_never_needs_ip(self):
        env = importlib.import_module('ota_env')
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/'token.h'
            env.write_header({'PET_OTA_TOKEN': 'b'*64}, path)
            self.assertIn('#define PET_OTA_BUILD_TOKEN "'+'b'*64+'"', path.read_text())
            before = path.stat().st_mtime_ns
            env.write_header({'PET_OTA_TOKEN': 'b'*64}, path)
            self.assertEqual(path.stat().st_mtime_ns, before)

    def image(self, path):
        data = bytearray(512)
        data[0] = 0xe9
        struct.pack_into('<I', data, 32, 0xabcd5432)
        data[80:89] = b'desk_pet\0'
        path.write_bytes(data)
        return bytes(data)

    def test_upload_sends_binary_length_and_auth_and_reports_http_errors(self):
        upload = importlib.import_module('ota_upload')
        received = []
        class Handler(BaseHTTPRequestHandler):
            def do_POST(self):
                data = self.rfile.read(int(self.headers['Content-Length']))
                received.append((self.path, self.headers['Authorization'], data))
                self.send_response(200 if len(received) == 1 else 401)
                self.end_headers()
                self.wfile.write(b'{"ok":true,"rebooting":true}' if len(received) == 1 else b'Invalid OTA token')
            def log_message(self, *args):
                pass
        with tempfile.TemporaryDirectory() as tmp, HTTPServer(('127.0.0.1', 0), Handler) as server:
            thread = threading.Thread(target=server.serve_forever, daemon=True)
            thread.start()
            try:
                path = Path(tmp)/'desk_pet.bin'
                data = self.image(path)
                token = 'c'*64
                result = upload.upload('127.0.0.1', token, path, port=server.server_port)
                self.assertTrue(result['ok'])
                self.assertEqual(received[0], ('/ota', 'Bearer '+token, data))
                with self.assertRaisesRegex(ValueError, 'HTTP 401') as error:
                    upload.upload('127.0.0.1', token, path, port=server.server_port)
                self.assertNotIn(token, str(error.exception))
            finally:
                server.shutdown()
                thread.join()

    def test_rejects_merged_or_wrong_project_before_network(self):
        upload = importlib.import_module('ota_upload')
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/'image.bin'
            path.write_bytes(b'\xe9'+b'\xff'*511)
            with self.assertRaises(ValueError):
                upload.validate_image(path)
            self.image(path)
            self.assertEqual(upload.validate_image(path), 512)
            data = bytearray(path.read_bytes());data[80] = ord('x');path.write_bytes(data)
            with self.assertRaises(ValueError):
                upload.validate_image(path)
