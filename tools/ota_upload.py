"""Upload desk_pet.bin using the IP and token in the project's .env file."""
import argparse
import http.client
import json
from pathlib import Path
import struct
import sys

from ota_env import ROOT, get_ip, get_token, load_env


def validate_image(path):
    path = Path(path)
    size = path.stat().st_size
    with path.open('rb') as image:
        prefix = image.read(288)
    if not 288 <= size <= 7*1024*1024 or len(prefix) != 288:
        raise ValueError('Application image must be 288 bytes..7 MiB')
    if (prefix[0] != 0xe9 or struct.unpack_from('<I', prefix, 32)[0] != 0xabcd5432
            or prefix[80:112].split(b'\0', 1)[0] != b'desk_pet'):
        raise ValueError('Expected build/desk_pet.bin, not merged-binary.bin or another project')
    return size


def upload(ip, token, path, *, port=80):
    ip = get_ip({'PET_IP': ip})
    token = get_token({'PET_OTA_TOKEN': token})
    size = validate_image(path)
    connection = http.client.HTTPConnection(ip, port, timeout=30)
    try:
        with Path(path).open('rb') as image:
            connection.request('POST', '/ota', body=image, headers={
                'Authorization': 'Bearer '+token,
                'Content-Type': 'application/octet-stream',
                'Content-Length': str(size),
                'Connection': 'close',
            })
            response = connection.getresponse()
            body = response.read(4096)
        if response.status != 200:
            detail = body.decode('utf-8', errors='replace').strip().replace(token, '[redacted]')
            raise ValueError(f'HTTP {response.status}: {detail}')
        try:
            result = json.loads(body)
        except ValueError:
            raise ValueError('Device returned an invalid OTA response') from None
        if not isinstance(result, dict) or result.get('ok') is not True:
            raise ValueError('Device did not confirm firmware acceptance')
        return result
    finally:
        connection.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--env', type=Path, default=ROOT/'.env', help='Settings file (default: project .env)')
    parser.add_argument('--file', type=Path, default=ROOT/'build/desk_pet.bin', help='Application binary')
    args = parser.parse_args()
    try:
        values = load_env(args.env)
        ip, token = get_ip(values), get_token(values)
        print(f'Uploading {args.file.name} to {ip}...')
        upload(ip, token, args.file)
        print('Firmware accepted. The board will restart shortly.')
        return 0
    except (OSError, ValueError, http.client.HTTPException) as error:
        print(f'OTA upload: {error}', file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        print('OTA upload interrupted', file=sys.stderr)
        return 130


if __name__ == '__main__':
    raise SystemExit(main())
