#!/usr/bin/env python3
"""
Checks that OpenCV + marker detection + steering logic work on this machine.
No camera or robot needed:  python3 self_test.py
"""

import math

import cv2
import numpy as np

from brain import ROBOT_ID, PERSON_ID, Brain, Tracker


def scene(markers, size=(480, 640)):
    """Draw markers onto a grey 'floor': markers = [(id, x, y, heading_deg)]"""
    img = np.full(size + (3,), 170, np.uint8)
    d = cv2.aruco.getPredefinedDictionary(cv2.aruco.DICT_4X4_50)
    for mid, x, y, hdg in markers:
        gen = cv2.aruco.generateImageMarker if hasattr(cv2.aruco, "generateImageMarker") else cv2.aruco.drawMarker
        m = cv2.cvtColor(gen(d, mid, 60), cv2.COLOR_GRAY2BGR)
        tile = cv2.copyMakeBorder(m, 15, 15, 15, 15, cv2.BORDER_CONSTANT, value=(255, 255, 255))
        # printed marker's "up" = heading -90 deg in image coords; rotate the tile to the wanted heading
        rot = cv2.getRotationMatrix2D((45, 45), -(hdg + 90), 1.0)
        rot[0, 2] += x - 45
        rot[1, 2] += y - 45
        warped = cv2.warpAffine(tile, rot, (size[1], size[0]), borderValue=(0, 0, 0))
        mask = cv2.warpAffine(np.full((90, 90), 255, np.uint8), rot, (size[1], size[0]))
        img[mask > 0] = warped[mask > 0]
    return img


def check(name, cond):
    print(("PASS " if cond else "FAIL ") + name)
    return cond


def main():
    t = Tracker()
    ok = True
    for hdg in (0, 90, -135, 180):
        poses = t.detect(scene([(ROBOT_ID, 300, 240, hdg)]))
        p = poses.get(ROBOT_ID)
        got = math.degrees(p.heading) if p else None
        ok &= check(f"robot marker found, heading {hdg} -> {got and round(got)}",
                    p is not None and abs((got - hdg + 180) % 360 - 180) < 5)

    # Steering: robot faces right (0 deg), target straight below on screen (+90 deg, clockwise)
    b = Brain(turn_sign=1)
    poses = t.detect(scene([(ROBOT_ID, 200, 150, 0)]))
    b.start("goto", (200, 400))
    ok &= check("target clockwise -> spin_right", b.step(1.0, poses) == "spin_right")
    b.turn_sign = -1
    b.phase = "turn"
    ok &= check("flipped calibration -> spin_left", b.step(1.1, poses) == "spin_left")

    b = Brain(turn_sign=1)
    b.start("goto", (500, 150))
    ok &= check("target straight ahead -> walk", b.step(2.0, poses) == "cpg_trot")
    b.start("goto", (220, 150))
    ok &= check("target very close -> arrive + stop", b.step(2.1, poses) is None and b.mode == "idle")

    b = Brain(turn_sign=1)
    b.start("come")
    poses = t.detect(scene([(ROBOT_ID, 150, 240, 180), (PERSON_ID, 520, 240, 0)]))
    ok &= check("come: person behind robot -> turn", b.step(3.0, poses) in ("spin_left", "spin_right"))
    ok &= check("robot lost -> stop", b.step(9.0, {}) is None)

    print("\nALL GOOD" if ok else "\nSOMETHING FAILED")
    raise SystemExit(0 if ok else 1)


if __name__ == "__main__":
    main()
