#!/usr/bin/env python3
"""
Sesame Robot — Real-Time Voice Controller powered by Gemini Live API (gemini-3.8-live)
======================================================================================
Streams bidirectional microphone/speaker audio with Gemini 3.8 Live and uses
non-blocking Function Calling to trigger Sesame's 8-DOF gaits, poses, and
animated OLED facial expressions (with automatic lip-sync while Gemini speaks!).

Usage:
  export GEMINI_API_KEY="your-api-key"
  python3 voice_control.py --ip 192.168.4.1          # Over Wi-Fi (AP or Home Network)
  python3 voice_control.py --serial /dev/cu.usbserial-0001  # Over USB Serial
  python3 voice_control.py --dry-run                 # Test voice + tool calls without hardware
"""

import argparse
import asyncio
import os
import sys
import threading
from typing import Optional

import pyaudio
import requests
from google import genai
from google.genai import types

try:
    import serial
except ImportError:
    serial = None

# =====================================================================
# AUDIO STREAMING CONFIGURATION (Gemini Live API Spec)
# =====================================================================
FORMAT = pyaudio.paInt16
CHANNELS = 1
SEND_SAMPLE_RATE = 16000      # 16kHz 16-bit mono PCM input to Gemini
RECEIVE_SAMPLE_RATE = 24000   # 24kHz 16-bit mono PCM output from Gemini
CHUNK_SIZE = 1024

MODEL_ID = "gemini-3.8-live"

# =====================================================================
# SESAME ROBOT COMMAND & EXPRESSION CATALOG
# =====================================================================
VALID_COMMANDS = [
    # 50Hz CPG & Dynamic Locomotion Gaits
    "lion", "cpg_trot", "spin_left", "spin_right", "vortex",
    "forward", "backward", "left", "right",
    "trot", "bound", "pace", "crawl",
    "strafe_left", "strafe_right", "balance", "moonwalk", "prowl",
    # Expressive Poses & Emotes
    "stand", "rest", "stop", "wave", "dance", "swim", "point",
    "pushup", "bow", "cute", "freaky", "worm", "shake", "shrug",
    "dead", "crab", "wiggle", "twist", "bounce",
]

VALID_FACES = [
    "happy", "excited", "love", "cute", "surprised",
    "thinking", "confused", "sleepy", "sad", "angry", "default",
]

# Serial CLI mapping for optional --serial mode
SERIAL_CMD_MAP = {
    "forward": "rn wf", "backward": "rn wb", "left": "rn tl", "right": "rn tr",
    "rest": "rn rs", "stand": "rn st", "stop": "rn st",
    "wave": "rn wv", "dance": "rn dn", "swim": "rn sw", "point": "rn pt",
    "pushup": "rn pu", "bow": "rn bw", "cute": "rn ct", "freaky": "rn fk",
    "worm": "rn wm", "shake": "rn sk", "shrug": "rn sg", "dead": "rn dd",
    "crab": "rn cb", "trot": "rn trt", "bound": "rn bd", "pace": "rn pc",
    "crawl": "rn cr", "strafe_left": "rn sl", "strafe_right": "rn sr",
    "balance": "rn bl", "moonwalk": "rn mw", "prowl": "rn pr",
    "wiggle": "rn wg", "twist": "rn tw", "bounce": "rn bc",
    "cpg_trot": "rn cpg", "lion": "rn ln", "spin_left": "rn spl",
    "spin_right": "rn spr", "vortex": "rn vx",
}


class SesameBridge:
    """Dispatches non-blocking movement and OLED face commands to Sesame Robot."""

    def __init__(self, ip: str, serial_port: Optional[str] = None, dry_run: bool = False):
        self.base_url = f"http://{ip}/api/command"
        self.dry_run = dry_run
        self.current_mood = "happy"
        self.is_talking = False
        self.ser = None

        if serial_port and not dry_run:
            if serial is None:
                raise RuntimeError("pyserial is required for --serial mode (pip install pyserial)")
            self.ser = serial.Serial(serial_port, 115200, timeout=0.2)
            print(f"[Serial] Connected to Sesame on {serial_port}")

    def send(self, command: Optional[str] = None, face: Optional[str] = None) -> dict:
        """Send a gait/pose command and/or OLED face expression to Sesame."""
        payload = {}
        if command:
            cmd = command.lower().strip()
            if cmd in VALID_COMMANDS:
                payload["command"] = cmd
        if face:
            f = face.lower().strip()
            if f.startswith("talk_"):
                self.current_mood = f.replace("talk_", "")
            elif f in VALID_FACES:
                self.current_mood = f
            payload["face"] = f

        if not payload:
            return {"status": "ignored", "reason": "No valid command or face provided"}

        if self.dry_run:
            print(f"  🤖 [DRY-RUN -> SESAME] {payload}")
            return {"status": "ok", "mode": "dry-run", "sent": payload}

        # Option A: USB Serial CLI
        if self.ser is not None and "command" in payload:
            cli_str = SERIAL_CMD_MAP.get(payload["command"], "rn st")
            try:
                self.ser.write((cli_str + "\n").encode("utf-8"))
                print(f"  🤖 [SERIAL -> SESAME] {cli_str} ({payload})")
                return {"status": "ok", "mode": "serial", "sent": cli_str}
            except Exception as exc:
                return {"status": "error", "error": str(exc)}

        # Option B: Wi-Fi HTTP POST /api/command (run in background thread so audio never stutters)
        def _post():
            try:
                resp = requests.post(self.base_url, json=payload, timeout=1.5)
                print(f"  🤖 [HTTP -> SESAME] {payload} -> {resp.status_code}")
            except Exception as exc:
                print(f"  ⚠️ [HTTP Warning] Could not reach {self.base_url}: {exc}")

        threading.Thread(target=_post, daemon=True).start()
        return {"status": "dispatched", "sent": payload}

    def set_talking_state(self, talking: bool):
        """Automatically lip-sync the OLED display (talk_<mood> while Gemini speaks)."""
        if talking == self.is_talking:
            return
        self.is_talking = talking
        mood = self.current_mood if self.current_mood not in ("default", "cute") else "happy"
        face_name = f"talk_{mood}" if talking else mood
        self.send(face=face_name)


# =====================================================================
# GEMINI 3.8 LIVE TOOL DECLARATION (NON_BLOCKING)
# =====================================================================
SESAME_TOOL_DECLARATION = types.FunctionDeclaration(
    name="control_sesame_robot",
    description=(
        "Execute a physical movement gait, dance, or pose on the Sesame 8-DOF quadruped robot, "
        "and/or set the emotional expression on its 128x64 OLED face display. "
        "Always call this tool immediately whenever the user asks Sesame to move, walk, sprint, "
        "spin, dance, wave, do a trick, stop, rest, or change its mood."
    ),
    behavior="NON_BLOCKING",
    parameters=types.Schema(
        type="OBJECT",
        properties={
            "command": types.Schema(
                type="STRING",
                enum=VALID_COMMANDS,
                description=(
                    "Movement gait or pose to run: "
                    "'lion' (predator crouch & accelerating rotary gallop sprint), "
                    "'cpg_trot' (50Hz smooth sinusoidal trot), "
                    "'spin_left' / 'spin_right' (zero-radius spin around center), "
                    "'vortex' (accelerating cyclone spin), "
                    "'forward', 'backward', 'left', 'right', "
                    "'trot', 'bound', 'pace', 'crawl', 'strafe_left', 'strafe_right', "
                    "'balance' (3-axis gimbal torso), 'moonwalk', 'prowl', "
                    "'wave', 'dance', 'swim', 'point', 'pushup', 'bow', 'cute', "
                    "'freaky', 'worm', 'shake', 'shrug', 'dead' (play dead), 'crab', "
                    "'wiggle', 'twist', 'bounce', 'stand', 'rest', or 'stop'."
                ),
            ),
            "face": types.Schema(
                type="STRING",
                enum=VALID_FACES,
                description="Base emotional expression for the robot's OLED eyes.",
            ),
        },
        required=["command", "face"],
    ),
)

SYSTEM_INSTRUCTION = """You are Sesame, a playful, affectionate, and expressive 8-DOF quadruped pet robot!
You have an animated OLED face and 8 servo motors that let you walk, trot, sprint like a lion, spin around your center, moonwalk, dance, wave, play dead, and do pushups.

Rules:
1. Whenever the user asks you to move, do a trick, stop, or reacts emotionally, IMMEDIATELY call `control_sesame_robot(command, face)`.
2. Keep your spoken replies short, lively, and full of personality (1-2 sentences max).
3. Examples of matching requests to commands:
   - "Catch that prey!" / "Run fast like a lion!" -> command="lion", face="angry"
   - "Walk smoothly" / "Trot forward" -> command="cpg_trot", face="happy"
   - "Spin around!" / "Rotate in place" -> command="spin_left" or "vortex", face="excited"
   - "Say hello" -> command="wave", face="happy"
   - "Show off your moves" -> command="moonwalk" or "dance", face="excited"
   - "Bang! You're shot!" -> command="dead", face="surprised"
   - "Go to sleep" / "Lie down" -> command="rest", face="sleepy"
   - "Stand up" / "Stop" -> command="stand", face="happy"
"""


class GeminiLiveVoiceController:
    """Manages bidirectional audio streaming and tool execution with Gemini 3.8 Live."""

    def __init__(self, bridge: SesameBridge):
        self.bridge = bridge
        self.client = genai.Client()
        self.pya = pyaudio.PyAudio()
        self.audio_in_queue: asyncio.Queue[bytes] = asyncio.Queue()
        self.mic_stream = None
        self.spk_stream = None

    async def capture_microphone(self, session):
        """Continuously reads 16kHz PCM chunks from the microphone and streams to Gemini."""
        mic_info = self.pya.get_default_input_device_info()
        self.mic_stream = await asyncio.to_thread(
            self.pya.open,
            format=FORMAT,
            channels=CHANNELS,
            rate=SEND_SAMPLE_RATE,
            input=True,
            input_device_index=mic_info["index"],
            frames_per_buffer=CHUNK_SIZE,
        )
        print(f"🎙️  Microphone active ({mic_info['name']}). Speak to Sesame anytime!")

        while True:
            data = await asyncio.to_thread(
                self.mic_stream.read, CHUNK_SIZE, exception_on_overflow=False
            )
            await session.send_realtime_input(
                audio=types.Blob(data=data, mime_type=f"audio/pcm;rate={SEND_SAMPLE_RATE}")
            )

    async def play_speaker(self):
        """Plays 24kHz PCM audio chunks received from Gemini and triggers OLED lip-sync."""
        self.spk_stream = await asyncio.to_thread(
            self.pya.open,
            format=FORMAT,
            channels=CHANNELS,
            rate=RECEIVE_SAMPLE_RATE,
            output=True,
        )
        while True:
            chunk = await self.audio_in_queue.get()
            self.bridge.set_talking_state(True)
            await asyncio.to_thread(self.spk_stream.write, chunk)
            if self.audio_in_queue.empty():
                self.bridge.set_talking_state(False)

    async def receive_from_gemini(self, session):
        """Handles server events: audio playback, transcriptions, interruptions, and tool calls."""
        while True:
            async for response in session.receive():
                server_content = response.server_content
                if server_content is not None:
                    # Handle barge-in / user interruption
                    if server_content.interrupted:
                        while not self.audio_in_queue.empty():
                            self.audio_in_queue.get_nowait()
                        self.bridge.set_talking_state(False)
                        print("\n⚡ [Interrupted by user]")

                    # Stream incoming 24kHz audio parts to speaker queue
                    if server_content.model_turn:
                        for part in server_content.model_turn.parts:
                            if part.inline_data and isinstance(part.inline_data.data, bytes):
                                self.audio_in_queue.put_nowait(part.inline_data.data)

                    # Print live transcripts
                    if server_content.input_transcription and server_content.input_transcription.text:
                        print(f"\n🗣️  You: {server_content.input_transcription.text}", end="", flush=True)
                    if server_content.output_transcription and server_content.output_transcription.text:
                        print(f"\n🐾 Sesame: {server_content.output_transcription.text}", end="", flush=True)

                    if server_content.turn_complete:
                        self.bridge.set_talking_state(False)

                # Handle non-blocking function calls to move Sesame Robot
                if response.tool_call:
                    function_responses = []
                    for fc in response.tool_call.function_calls:
                        if fc.name == "control_sesame_robot":
                            args = fc.args or {}
                            cmd = args.get("command", "stand")
                            face = args.get("face", "happy")
                            print(f"\n🔧 [Tool Call] control_sesame_robot(command='{cmd}', face='{face}')")
                            result = self.bridge.send(command=cmd, face=face)
                            function_responses.append(
                                types.FunctionResponse(
                                    id=fc.id,
                                    name=fc.name,
                                    response={
                                        "result": result,
                                        "scheduling": "INTERRUPT",
                                    },
                                )
                            )
                    if function_responses:
                        await session.send_tool_response(function_responses=function_responses)

    async def run(self):
        config = types.LiveConnectConfig(
            response_modalities=["AUDIO"],
            system_instruction=types.Content(
                parts=[types.Part.from_text(text=SYSTEM_INSTRUCTION)]
            ),
            tools=[types.Tool(function_declarations=[SESAME_TOOL_DECLARATION])],
            input_audio_transcription=types.AudioTranscriptionConfig(),
            output_audio_transcription=types.AudioTranscriptionConfig(),
        )

        print("====================================================")
        print(f" 🐾 Sesame Robot — Gemini Live Voice Agent ({MODEL_ID})")
        print("====================================================")
        async with self.client.aio.live.connect(model=MODEL_ID, config=config) as session:
            await asyncio.gather(
                self.capture_microphone(session),
                self.receive_from_gemini(session),
                self.play_speaker(),
            )

    def close(self):
        if self.mic_stream:
            self.mic_stream. close()
        if self.spk_stream:
            self.spk_stream.close()
        self.pya.terminate()


def main():
    global MODEL_ID
    parser = argparse.ArgumentParser(description="Sesame Robot Gemini Live Voice Controller")
    parser.add_argument(
        "--ip",
        default="192.168.4.1",
        help="Sesame Robot IP address (default: 192.168.4.1 in AP mode, or sesame-robot.local)",
    )
    parser.add_argument(
        "--serial",
        default=None,
        help="Optional USB Serial port (e.g., /dev/cu.usbserial-0001) instead of Wi-Fi HTTP",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Run voice chat and print robot commands without sending to hardware",
    )
    parser.add_argument(
        "--model",
        default=MODEL_ID,
        help=f"Gemini Live model id (default: {MODEL_ID}). Run gemini_hello.py to list the ones your key can use",
    )
    args = parser.parse_args()
    MODEL_ID = args.model

    if not os.environ.get("GEMINI_API_KEY"):
        print("❌ Error: GEMINI_API_KEY environment variable is not set.")
        print("   Run: export GEMINI_API_KEY='your_api_key'")
        sys.exit(1)

    bridge = SesameBridge(ip=args.ip, serial_port=args.serial, dry_run=args.dry_run)
    controller = GeminiLiveVoiceController(bridge)
    try:
        asyncio.run(controller.run())
    except KeyboardInterrupt:
        print("\n👋 Stopping Sesame Voice Controller...")
    finally:
        controller.close()


if __name__ == "__main__":
    main()

