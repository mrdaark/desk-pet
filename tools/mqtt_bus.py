"""MQTT sender shared by the command wrapper and notification CLI."""
import json
import os
import re
import threading
from urllib.parse import urlparse

class Publisher:
    def __init__(self):
        import paho.mqtt.client as mqtt
        uri = urlparse(os.getenv('PET_MQTT_URI', 'mqtt://localhost:1883'))
        if uri.scheme not in ('mqtt', 'mqtts') or not uri.hostname or uri.username or uri.password:
            raise ValueError('Use mqtt://host:port; credentials go in PET_MQTT_USER/PET_MQTT_PASSWORD')
        device = os.getenv('PET_DEVICE_ID', 'desk-pet')
        if not re.fullmatch(r'[A-Za-z0-9_-]{1,48}', device):
            raise ValueError('Invalid PET_DEVICE_ID')
        self.prefix = f'deskpet/{device}'
        self.connected = threading.Event()
        self.client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
        self.client.on_connect = lambda c, u, f, reason, props: self.connected.set() if reason == 0 else None
        self.client.on_disconnect = lambda *args: self.connected.clear()
        user = os.getenv('PET_MQTT_USER')
        if user: self.client.username_pw_set(user, os.getenv('PET_MQTT_PASSWORD', ''))
        if uri.scheme == 'mqtts': self.client.tls_set(ca_certs=os.getenv('PET_MQTT_CA') or None)
        self.client.connect_async(uri.hostname, uri.port or (8883 if uri.scheme == 'mqtts' else 1883), 30)
        self.client.loop_start()
        self.connected.wait(2)

    def send(self, topic, data):
        if not self.connected.is_set(): raise OSError('MQTT broker unavailable')
        payload = json.dumps(data, ensure_ascii=False, separators=(',', ':'))
        if len(payload.encode()) > 2048: raise ValueError('Payload exceeds 2048 bytes')
        result = self.client.publish(f'{self.prefix}/{topic}', payload, qos=1, retain=False)
        result.wait_for_publish(timeout=2)
        if not result.is_published(): raise OSError('MQTT publish timeout')

    def task(self, **data): self.send('task', data)
    def close(self):
        self.client.disconnect()
        self.client.loop_stop()
