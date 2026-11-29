#!/usr/bin/env python3
"""
Gemini API - first steps (needs only:  pip install google-genai)

  export GEMINI_API_KEY="paste-your-key-here"     # in the terminal, never in a file you commit
  python3 gemini_hello.py                         # 1) checks the key  2) asks Gemini to pick a robot move
  python3 gemini_hello.py "I am so tired today"   # try your own sentence

This is the whole idea behind voice_control.py, without the microphone:
  you send text -> Gemini answers with JSON -> we would send that command to Coconut.
"""

import json
import os
import sys

from google import genai
from google.genai import types

COMMANDS = ["stand", "rest", "wave", "dance", "bow", "wiggle", "pushup", "forward", "spin_left", "dead"]
FACES = ["happy", "excited", "love", "surprised", "confused", "sleepy", "sad", "angry"]

key = os.environ.get("GEMINI_API_KEY")
if not key:
    sys.exit('No key found. Run:  export GEMINI_API_KEY="your-key"   then try again.')

# 1. The client is your connection to Gemini. It reads the key you give it.
client = genai.Client(api_key=key)

# 2. Which models can this key use?  (Also proves the key works.)
text_models, live_models = [], []
for m in client.models.list():
    actions = m.supported_actions or []
    name = m.name.replace("models/", "")
    if "bidiGenerateContent" in actions:
        live_models.append(name)          # real-time voice models, for voice_control.py --model
    elif "generateContent" in actions and "flash" in name:
        text_models.append(name)
print("Key works!")
print("Fast text models :", ", ".join(text_models[:8]) or "(none listed)")
print("Live voice models:", ", ".join(live_models) or "(none listed)")
if not text_models:
    sys.exit("No text model available for this key.")

# 3. Ask a question. system_instruction = who Gemini should be; contents = what the person said.
#    Newest non-preview flash model. Edit this line if you want a specific one.
stable = [n for n in text_models if "preview" not in n and "exp" not in n]
model = sorted(stable or text_models)[-1]
said = " ".join(sys.argv[1:]) or "Hello Coconut! Show me you are happy to see me."
reply = client.models.generate_content(
    model=model,
    contents=said,
    config=types.GenerateContentConfig(
        system_instruction=(
            "You are Coconut, a small playful four-legged robot. Reply ONLY with JSON: "
            f'{{"say": "<one short sentence>", "command": one of {COMMANDS}, "face": one of {FACES}}}'
        ),
        response_mime_type="application/json",   # forces valid JSON back
    ),
)
answer = json.loads(reply.text)
print(f"\nModel   : {model}")
print(f"You said: {said}")
print(f"Coconut : {answer}")
print("\nTo send it to the robot (laptop on Coconut's Wi-Fi):")
print(f"  curl -X POST http://192.168.4.1/api/command -H 'Content-Type: application/json' "
      f"-d '{json.dumps({'command': answer.get('command'), 'face': answer.get('face')})}'")
