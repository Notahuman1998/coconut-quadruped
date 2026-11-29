#!/usr/bin/env python3
"""
Makes the two printable markers:
  markers/marker0_robot.png   -> tape on Coconut's back, arrow pointing to the robot's FRONT
  markers/marker1_you.png     -> hold it / stick it on your shirt for "come to me" / "follow me"
Print at 100% and keep the white border around the black square (the detector needs it).
"""

import os

import cv2
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "markers")
SIDE = 600                       # marker pixels; print it around 5-8 cm wide for the robot


def marker_image(dictionary, mid, side):
    if hasattr(cv2.aruco, "generateImageMarker"):
        return cv2.aruco.generateImageMarker(dictionary, mid, side)
    return cv2.aruco.drawMarker(dictionary, mid, side)   # older OpenCV


def make(mid, label):
    d = cv2.aruco.getPredefinedDictionary(cv2.aruco.DICT_4X4_50)
    m = marker_image(d, mid, SIDE)
    pad = SIDE // 4
    sheet = np.full((SIDE + 2 * pad + 160, SIDE + 2 * pad), 255, np.uint8)
    top = 160
    sheet[top + pad:top + pad + SIDE, pad:pad + SIDE] = m
    cx = sheet.shape[1] // 2
    cv2.arrowedLine(sheet, (cx, 140), (cx, 30), 0, 10, tipLength=0.35)          # "this way is FRONT"
    cv2.putText(sheet, "FRONT", (cx + 30, 100), cv2.FONT_HERSHEY_SIMPLEX, 1.6, 0, 4)
    cv2.putText(sheet, label, (pad, sheet.shape[0] - 30), cv2.FONT_HERSHEY_SIMPLEX, 1.2, 0, 3)
    path = os.path.join(OUT, f"marker{mid}_{'robot' if mid == 0 else 'you'}.png")
    cv2.imwrite(path, sheet)
    print("wrote", path)


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    make(0, "ID 0 - COCONUT (arrow = robot front)")
    make(1, "ID 1 - YOU")
