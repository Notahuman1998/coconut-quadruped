#!/usr/bin/env python3
"""
WIRING property tests: they read the SOURCE CODE (nothing runs, nothing compiles).

RULE: every command name that something can SEND (a web button, a controller button, a voice
phrase, a sound pattern, the Atech remote, the Studio list) must be a command the robot's
dispatcher HANDLES (include/command-processor.h, executeActiveCommand).

BUG it guards: a command that is spelled differently on the sending side and the receiving side
does nothing, silently. (We hit the same family twice: the serial 'standup' command called a
function that did not exist, and buttons whose JavaScript was left behind after the button was
removed.) No other test can see this, because each side is correct on its own.
"""
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))


def read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8", errors="replace") as f:
        return f.read()


def between(text, start, end):
    a = text.index(start)
    return text[a:text.index(end, a)]


# ---- what the robot HANDLES -------------------------------------------------
dispatcher = read("include/command-processor.h")
handled = set(re.findall(r'cmd == "([a-z0-9_]+)"', between(dispatcher, "inline void executeActiveCommand", "inline void runRecordedSequence")))
handled |= {"stop", "alive_on", "alive_off"}          # runVoiceCommand() in voice/voice-control.h answers these before the dispatcher
handled |= {"my%d" % i for i in range(1, 9)}           # the dispatcher's "my1".."my8" prefix rule
handled |= {"none"}                                    # a controller button left empty on purpose (stadia-ble.h ignores it)

# ---- what can SEND commands -------------------------------------------------
senders = {}


def add(cmd, where):
    senders.setdefault(cmd, set()).add(where)


studio = read("include/studio/move-studio.h")
for c in re.findall(r'\{"([a-z0-9_]+)",\s*"', between(studio, "STUDIO_COMMANDS[]", "STUDIO_COMMAND_COUNT")):
    add(c, "the Studio's allowed list (move-studio.h)")
for c in re.findall(r'"([a-z0-9_]+)"', between(studio, "PAD_DEFAULT_CMDS", "char padCmd")):
    add(c, "the controller's default buttons (move-studio.h)")

stadia = read("include/gamepad/stadia-ble.h")
body = stadia[stadia.index("void updateStadiaPad()"):]
for line in body.splitlines():                          # only lines that PICK a command (not face names or log text)
    if re.search(r'\bwant\s*=|startCommand\(|timedCommand\s*=|currentCommand\s*(?:=|==|!=)', line):
        for c in re.findall(r'"([a-z][a-z0-9_]+)"', line):
            add(c, "the Stadia pad code (stadia-ble.h)")

for path in ("src/controller_atech/main.cpp", "src/controller_atech/games.h", "src/controller_atech/arcade.h", "src/controller_atech/shout.h"):
    for call in re.findall(r"sendCommand\(([^;]*?)\);", read(path)):
        for c in re.findall(r'"([a-z0-9_]+)"', call):
            add(c, "the Atech remote (%s)" % os.path.basename(path))

for c in re.findall(r'\{"[^"]*",\s*"([a-z0-9_]+)"\}', read("include/voice/phrases.h")):
    add(c, "a voice phrase (voice/phrases.h)")
for c in re.findall(r'#define SOUND_CMD_\w+\s+"([a-z0-9_]*)"', read("include/config.h")):
    if c:
        add(c, "a sound pattern (config.h SOUND_CMD_*)")

page = read("include/captive-portal.h")
for c in re.findall(r"""onclick="pose\('([a-z0-9_]+)'""", page):
    add(c, "a button on the main web page")
for c in re.findall(r"""/cmd\?pose=([a-z0-9_]+)""", page):
    add(c, "the main web page's JavaScript")

# ---- the property ------------------------------------------------------------
failures = []
for cmd in sorted(senders):
    if cmd not in handled:
        failures.append("'%s' is sent by %s, but the robot has no handler for it" % (cmd, "; ".join(sorted(senders[cmd]))))

print("%-6s every_command_has_a_handler   %d command names from %d kinds of sender checked against %d handled names" % (
    "FAIL" if failures else "PASS", len(senders), len({w.split(" (")[0] for s in senders.values() for w in s}), len(handled)))
for f in failures:
    print("         " + f)
print("         guards: a typo between sender and receiver makes a button silently do nothing")
sys.exit(1 if failures else 0)
