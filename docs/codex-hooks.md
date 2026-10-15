# Codex CLI и Codex app → Desk Pet

Обработчик `tools/codex_hook.py` получает JSON хуков через stdin и отправляет сообщения в существующий Mosquitto. Новая прошивка не требуется. Скрипт должен запускаться на компьютере, где выполняется **локальная** сессия Codex, с доступом к брокеру. Облачные задачи и удалённые execution environments требуют отдельной установки в своей среде.

## События

| Хук | Поведение |
|---|---|
| `UserPromptSubmit` | task `working` |
| `PermissionRequest` | task `waiting` + уведомление «Нужно подтверждение» |
| `PreToolUse`, только `request_user_input` | task `waiting` + текст вопроса |
| `PostToolUse` | task `working` после ответа на вопрос или завершения инструмента, для которого ранее запрашивалось разрешение |
| `Stop` | task `idle` + «Есть ответ» и первые 256 символов ответа |
| `Interrupt` | task `idle`, без уведомления о результате |

Уведомления содержат название каталога проекта, живут 5 минут и не retained. Текст ответа может содержать приватную информацию: он передаётся твоему MQTT-брокеру и показывается на устройстве. Для TLS настрой `mqtts://` и при необходимости `PET_MQTT_CA`.

`Stop` означает окончание ответа, а не доказательство завершения задачи. Обычный вопрос в тексте также будет «Есть ответ». Специальный вопрос определяется по имени инструмента `request_user_input` (также поддерживается `functions.request_user_input`); конкретная версия клиента может предоставлять его иначе. Это нужно проверить в обоих клиентах.

Скрипт не принимает решений о разрешениях и возвращает `{}` даже при сбое MQTT. Для обычных завершений инструментов без ожидающего разрешения подключение к MQTT не открывается. Повторы одинакового события подавляются SQLite в течение суток, в том числе между процессами. Разные session/turn/tool ids дают разные события. На устройстве также действует дедупликация id. Прерывание или ошибка сети могут привести к частичной доставке; повтор допускается, ошибки не меняют результат Codex.

Состояние task у текущей прошивки истекает через 2 минуты без обновления. Heartbeat во время долгого ответа здесь нет; итоговое уведомление всё равно отправится. Несколько сессий используют один слот активности питомца: он показывает последнее полученное состояние. Старые уведомления требуют обычного подтверждения на устройстве и не удаляются автоматически при ответе в Codex.

## 1. Настройки на Mac или Linux

Из каталога репозитория:

```bash
git pull
python3 -m venv .venv
.venv/bin/pip install -r tools/requirements.txt
mkdir -p ~/.config/desk-pet
cp -n examples/codex-mqtt.json ~/.config/desk-pet/codex.json
chmod 600 ~/.config/desk-pet/codex.json
```

Отредактируй `~/.config/desk-pet/codex.json`: адрес, пользователя, пароль и device id, совпадающий с прошивкой. Для другого брокера измени пример `192.168.1.103`. Файл читается при каждом запуске, поэтому GUI-приложению не нужны `export` из терминала. Указанные значения имеют приоритет над переменными окружения; отсутствующие необязательные значения могут браться из окружения. Этот файл с паролем хранится вне репозитория.

## 2. Проверка MQTT до установки хуков

```bash
printf '%s\n' '{"hook_event_name":"Stop","session_id":"test","turn_id":"test-1","cwd":"/tmp/desk-pet-test","last_assistant_message":"Проверка связи с Codex"}' \
  | .venv/bin/python tools/codex_hook.py
```

Ожидается `{}` в терминале и «Есть ответ: desk-pet-test» на устройстве. При повторе используй новый `turn_id` (`test-2` и т. д.), иначе сработает защита от дублей. `desk-pet: hook unavailable (...)` в stderr означает сбой конфигурации, зависимости или доставки. Отсутствие сообщения об ошибке доказывает доставку брокеру, а отображение проверяется на самом ESP32.

## 3. Установка общих хуков

Следующая команда из корня репозитория добавляет хуки в `~/.codex/hooks.json`. Она сохраняет существующие записи, не добавляет повторно свои идентичные записи и создаёт резервную копию перед изменением. Пути к Python и обработчику записываются абсолютными, включая корректное экранирование пробелов. Если переместишь репозиторий, обнови пути в хуках; не запускай установку из временного checkout.

```bash
.venv/bin/python - <<'PY'
import json
from pathlib import Path
import shlex
import time

root = Path.cwd().resolve()
python = root / '.venv/bin/python'
script = root / 'tools/codex_hook.py'
assert python.exists() and script.exists(), 'Run from desk-pet repository root'
command = shlex.join([str(python), str(script)])
path = Path.home() / '.codex/hooks.json'
path.parent.mkdir(parents=True, exist_ok=True)
original = path.read_text() if path.exists() else None
data = json.loads(original) if original is not None else {}
hooks = data.setdefault('hooks', {})
for event in ('UserPromptSubmit', 'PermissionRequest', 'PreToolUse',
              'PostToolUse', 'Stop', 'Interrupt'):
    handler = {'type': 'command', 'command': command,
               'timeout': 3 if event == 'Interrupt' else 20}
    group = {'hooks': [handler]}
    if event == 'PreToolUse':
        group['matcher'] = r'^(functions\.)?request_user_input$'
    groups = hooks.setdefault(event, [])
    if group not in groups:
        groups.append(group)
updated = json.dumps(data, ensure_ascii=False, indent=2) + '\n'
if updated != original:
    if original is not None:
        backup = path.with_name('hooks.json.bak-' + str(time.time_ns()))
        backup.write_text(original)
    path.write_text(updated)
print('Configured:', path)
PY
```

Открой CLI, выполни `/hooks`, проверь и доверь добавленные определения. По официальной документации новые или изменённые пользовательские хуки пропускаются, пока они не доверены. Полностью перезапусти Codex app и создай новую **локальную** сессию. Если приложение отдельно предлагает проверить хуки, доверь те же определения. Не нужно отключать sandbox или автоматизировать подтверждения разрешений.

CLI и desktop используют Codex runtime, но установленная версия приложения может содержать другой runtime. Сначала проверь обычный ответ в CLI, затем в приложении; затем подтверждение команды и структурированный вопрос там, где клиент его поддерживает. Если приложение не показывает событие, пришли его версию, вывод `codex --version` и статус определений из `/hooks`. Поддержка конкретной установленной версии desktop пока не проверена.

Для удаления открой `~/.codex/hooks.json` и удали только обработчики, команда которых содержит путь к `tools/codex_hook.py`. Остальные хуки оставь. Настройки и кэш можно удалить отдельно: `~/.config/desk-pet/codex.json` и `~/.cache/desk-pet/codex.sqlite3`.

## Источники и проверка

- [OpenAI: Hooks](https://developers.openai.com/codex/hooks) — события, доверие, конфигурация, формат stdin/stdout и покрытие инструментов.
- [OpenAI: Codex App Server](https://learn.chatgpt.com/docs/app-server) — управление хуками в runtime.

`sh tests/run.sh` проверяет преобразование событий, границы протокола, дедупликацию, повтор после сбоя и безопасный stdout при ошибках. Реальное MQTT-подключение, события установленных CLI/app и отображение на ESP32 требуют проверки у пользователя.
