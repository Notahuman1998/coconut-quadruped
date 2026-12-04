#!/usr/bin/env python3
"""
Do the property tests really catch the bugs they claim to? Find out by putting each bug back.

  python3 tools/property_tests/mutants.py

For every bug below it copies the project to a temporary folder (your real files are never
touched), re-introduces the bug there (a one-line change), runs the tests, and checks that a
test turns red. "ESCAPED" would mean a bug the tests cannot see. This is called mutation testing.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))

# (what we break, file, text to find, text to put instead, tests that should notice)
MUTANTS = [
    ("pulse range back to the original 732-2929 us style (max 2929)", "include/config.h", "#define SERVO_MAX_PULSE_US 2320", "#define SERVO_MAX_PULSE_US 2929", ["pulses_stay_in_safe_range", "config_is_sane"]),
    ("waking servos jump to 90 deg instead of their last angle", "include/servo-controller.h", "int a = constrain(currentServoAngles[ch] + servoSubtrim[ch], servoMinAngle[ch], servoMaxAngle[ch]);", "int a = 90;", ["wake_is_gentle"]),
    ("wake-up switches all 8 servos on at once (no 60 ms gaps)", "include/servo-controller.h", "delay(60);", "delay(0);", ["wake_is_gentle"]),
    ("wake-up starts with the hips instead of the feet", "include/servo-controller.h", "{4, 5, 6, 7, 0, 1, 2, 3}", "{0, 1, 2, 3, 4, 5, 6, 7}", ["wake_is_gentle"]),
    ("a command while relaxed does not wake the servos", "include/servo-controller.h", "    if (servosRelaxed) wakeServosGently();\n", "", ["wake_is_gentle"]),
    ("glides jump instead of easing (no cosine)", "include/movements/movement-common.h", "float ease = 0.5f * (1.0f - cosf((float)M_PI * t));", "float ease = 1.0f;", ["glides_are_smooth", "studio_glide_is_guarded"]),
    ("Studio ignores the foot-lift limit (feet may go to 180)", "include/studio/move-studio.h", "a[ch] = studioClamp(ch, v[ch]);", "a[ch] = constrain(v[ch], 0, 180);", ["studio_guards_hold"]),
    ("Studio drops its minimum glide time", "include/studio/move-studio.h", "return max(STUDIO_MIN_GLIDE_MS, d * STUDIO_MS_PER_DEG);", "return STUDIO_MIN_GLIDE_MS;", ["studio_guards_hold", "studio_glide_is_guarded"]),
    ("controller map accepts any command (e.g. the hard gaits)", "include/studio/move-studio.h", "    if (!studioCommandAllowed(cmd)) continue;\n", "", ["pad_map_only_safe_commands"]),
    ("the wave also moves a hip (the energetic wave you rejected)", "include/movements/static-poses.h", "setServoAngle(L3, WAVE_TOP); delayWithFace(300);", "setServoAngle(L3, WAVE_TOP); setServoAngle(R1, 100); delayWithFace(300);", ["wave_only_moves_the_foot"]),
    ("the wave goes up to the 180 deg end-stop again", "include/config.h", "#define WAVE_TOP      165", "#define WAVE_TOP      180", ["config_is_sane", "wave_only_moves_the_foot"]),
    ("wave entry made faster than the 275 ms an MG90S needs", "include/config.h", "#define WAVE_ENTER_MS 300", "#define WAVE_ENTER_MS 150", ["config_is_sane"]),
    ("Studio speed rule weakened to 1 ms per degree", "include/config.h", "#define STUDIO_MS_PER_DEG    3", "#define STUDIO_MS_PER_DEG    1", ["config_is_sane"]),
    ("stand goes back to the instant jump that slammed the feet", "include/movements/static-poses.h", "smoothMoveServosTo(STAND_POSE, glideMsFor(STAND_POSE));", "for (int i = 0; i < 8; i++) setServoAngle(i, STAND_POSE[i]);", ["no_ground_hits"]),
    ("the Studio's copy of the stand pose drifts", "include/studio/move-studio.h", "int studioPoseTarget[8] = {135, 45, 45, 135, 0, 180, 0, 180};", "int studioPoseTarget[8] = {135, 45, 45, 135, 0, 175, 0, 180};", ["config_is_sane"]),
    ("the touch sensor is given the same GPIO as the I2C data line", "include/config.h", "#define TOUCH_PIN 7", "#define TOUCH_PIN 5", ["no_pin_used_twice"]),
    ("an allowed command longer than a button slot", "include/studio/move-studio.h", '{"sprinkler", "Sprinkler"}', '{"sprinkler_party_mode", "Sprinkler"}', ["pad_commands_fit_their_slot"]),
    ("emotion keyframes jump instead of gliding", "include/movements/emotions.h", "smoothMoveServosTo(t, max((int)frames[i].glideMs, maxDelta * EMO_MS_PER_DEG));   // never faster than the servo", "for (int k = 0; k < 8; k++) setServoAngle(k, t[k]);", ["emotions_are_gentle"]),
    ("an emotion ignores a cancel and keeps playing", "include/movements/emotions.h", "    if (currentCommand != name) break;\n", "", ["emotions_are_gentle"]),
    ("the shock absorber folds the knees all the way (90 deg lift)", "include/config.h", "#define SHOCK_CROUCH_LIFT     40", "#define SHOCK_CROUCH_LIFT     90", ["config_is_sane"]),
    ("kinematics: foot servo mapping flipped", "include/studio/studio-page.h", "const t2FromServo = (lg, s) => lg.down0 ? s - 90 : 90 - s;", "const t2FromServo = (lg, s) => lg.down0 ? 90 - s : s - 90;", ["servo_angle_round_trip", "down_means_down", "left_and_right_legs_mirror"]),
    ("kinematics: IK reports the wrong 'miss'", "include/studio/studio-page.h", "const miss = Math.abs(Math.hypot(r - KDIM.L1, z) - KDIM.L2);", "const miss = Math.abs(Math.hypot(r - KDIM.L1, z));", ["ik_miss_tells_the_truth", "ik_undoes_fk"]),
    ("a command misspelled on the receiving side", "include/command-processor.h", 'cmd == "wave_left"', 'cmd == "wave_lef"', ["every_command_has_a_handler"]),
]


def run(tmp, kind):
    """Run one part of the suite inside the copy; return the names of tests that FAILED."""
    if kind == "cpp":
        build = subprocess.run(["clang++", "-std=c++17", "-O1", "-w", "-Itools/property_tests/shim", "-Itools/servo_stress/shim", "-Iinclude", "-Iinclude/movements",
                                "tools/property_tests/props.cpp", "-o", "props"], cwd=tmp, capture_output=True, text=True)
        if build.returncode:
            return ["(does not compile)"]
        out = subprocess.run(["./props"], cwd=tmp, capture_output=True, text=True).stdout
    elif kind == "js":
        out = subprocess.run(["node", "tools/property_tests/kinematics.test.js"], cwd=tmp, capture_output=True, text=True).stdout
    else:
        out = subprocess.run(["python3", "-I", "tools/property_tests/wiring.py"], cwd=tmp, capture_output=True, text=True).stdout
    return re.findall(r"^FAIL\s+(\S+)", out, re.M)


def main():
    tmp = tempfile.mkdtemp(prefix="coconut_mutants_")
    for d in ("include", "tools/property_tests", "tools/servo_stress/shim", "src/controller_atech"):
        shutil.copytree(os.path.join(ROOT, d), os.path.join(tmp, d), ignore=shutil.ignore_patterns("__pycache__"))
    escaped = 0
    print("Putting %d bugs back, one at a time, in a copy of the project...\n" % len(MUTANTS))
    for what, path, old, new, expect in MUTANTS:
        full = os.path.join(tmp, path)
        original = open(full, encoding="utf-8").read()
        if old not in original:
            print("SKIPPED  %s  (the text to break is not in %s any more: update mutants.py)" % (what, path))
            continue
        open(full, "w", encoding="utf-8").write(original.replace(old, new, 1))
        kind = "js" if path.endswith("studio-page.h") else "py" if path.endswith("command-processor.h") else "cpp"
        failed = run(tmp, kind)
        open(full, "w", encoding="utf-8").write(original)            # put the copy back
        hit = [f for f in failed if f in expect]
        if hit:
            print("CAUGHT   %s\n           -> red: %s" % (what, ", ".join(failed)))
        elif failed:
            print("CAUGHT?  %s\n           -> red: %s (not the test I expected: %s)" % (what, ", ".join(failed), ", ".join(expect)))
        else:
            escaped += 1
            print("ESCAPED  %s\n           -> every test stayed green: a hole in the tests" % what)
    shutil.rmtree(tmp, ignore_errors=True)
    print("\n%d bug(s) escaped." % escaped)
    sys.exit(1 if escaped else 0)


if __name__ == "__main__":
    main()
