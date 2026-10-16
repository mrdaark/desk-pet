"""Read local OTA settings as data; never execute .env as shell code."""
import argparse
import ipaddress
from pathlib import Path
import re
import shlex
import sys

ROOT = Path(__file__).resolve().parents[1]


def load_env(path):
    values = {}
    for number, raw in enumerate(Path(path).read_text(encoding='utf-8-sig').splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith('#'):
            continue
        if line.startswith('export '):
            line = line[7:].lstrip()
        key, separator, value = line.partition('=')
        key = key.strip()
        if not separator or not re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]*', key) or key in values:
            raise ValueError(f'Invalid or duplicate .env assignment at line {number}')
        lexer = shlex.shlex(value, posix=True)
        lexer.whitespace_split = True
        lexer.commenters = '#'
        try:
            parts = list(lexer)
        except ValueError:
            raise ValueError(f'Invalid .env quoting at line {number}') from None
        if len(parts) > 1:
            raise ValueError(f'Quote values containing spaces at .env line {number}')
        values[key] = parts[0] if parts else ''
    return values


def get_token(values):
    token = values.get('PET_OTA_TOKEN', '')
    if not re.fullmatch(r'[A-Za-z0-9_-]{32,128}', token):
        raise ValueError('PET_OTA_TOKEN must contain 32..128 letters, digits, hyphens or underscores')
    return token


def get_ip(values):
    try:
        return str(ipaddress.IPv4Address(values.get('PET_IP', '')))
    except ipaddress.AddressValueError:
        raise ValueError('PET_IP must be the board IPv4 address, without http://, port or path') from None


def write_header(values, path):
    token = get_token(values)
    content = '#pragma once\n#define PET_OTA_BUILD_TOKEN "'+token+'"\n'
    path = Path(path)
    if not path.exists() or path.read_text() != content:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--env', type=Path, default=ROOT/'.env')
    parser.add_argument('--header', type=Path, required=True)
    args = parser.parse_args()
    try:
        write_header(load_env(args.env), args.header)
        return 0
    except (OSError, ValueError) as error:
        print(f'OTA configuration: {error}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
