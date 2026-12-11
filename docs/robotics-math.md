# 📐 Robotics Math

[← Back to the README](../README.md)

How each 2-joint leg is described with coordinate frames and a DH table, how forward and inverse kinematics turn "put the foot here" into servo angles, and how sine waves (a CPG) turn that into walking.

---

## 📐 Robotics Theory: DH Parameters, Kinematics & Gait Generation

If you are studying robotics, here is how **coordinate frames, Denavit-Hartenberg (DH) tables, Forward/Inverse Kinematics, and Central Pattern Generators (CPG)** connect directly to Sesame Robot's code.

> **Interactive version:** open `http://192.168.4.1/studio` → **📐 Kinematics**. Move one leg's joints (forward) or drag where the foot should go (inverse), and see the frames, the matrices with live numbers, the DH table and the servo angles, then send the leg to the real robot. It uses the closest-point inverse kinematics θ2 = atan2(z, r − L1) and explains why a 2-joint leg cannot reach every point.

---

### 1. Body-to-Hip Transformation (Translation + Rotation)

We define a **Body Frame $\{B\}$** at the geometric center of the robot's torso:
* $+X_B$ points **Forward** (nose)
* $+Y_B$ points **Left**
* $+Z_B$ points **Up**

Each of the 4 leg hips (`FR`, `FL`, `RR`, `RL`) is located at a translation vector $\mathbf{p}_{B \to H_i} = [\pm \frac{L}{2}, \pm \frac{W}{2}, 0]^T$ from the center of the body (where $L$ is body length and $W$ is body width), rotated by a mount angle $\psi_i$:

$$T_{B}^{H_i} = \begin{bmatrix} \cos\psi_i & -\sin\psi_i & 0 & x_{H_i} \\ \sin\psi_i & \cos\psi_i & 0 & y_{H_i} \\ 0 & 0 & 1 & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix}$$

---

### 2. Denavit-Hartenberg (DH) Parameter Table (Single 2-DOF Leg)

Each of Sesame's 4 legs is a **2-Link Serial Manipulator** (Coxa + Tibia/Foot) with two revolute joints ($\theta_1, \theta_2$):
* **Joint 1 ($\theta_1$ — Hip Yaw Servo `R1, L1, R2, L2`):** Rotates horizontally around the vertical $Z_0$ axis to swing the leg forward and backward.
* **Joint 2 ($\theta_2$ — Foot Pitch Servo `R3, L3, R4, L4`):** Rotates vertically around the horizontal $Z_1$ axis (twisted by $\alpha_1 = +90^\circ$ relative to $Z_0$) to lift or plant the foot.

The standard **Denavit-Hartenberg (DH) Table** for one leg is:

| Link $i$ | Joint Name | $\theta_i$ (Joint Angle) | $d_i$ (Link Offset) | $a_i$ (Link Length) | $\alpha_i$ (Link Twist) | Physical Meaning |
| :---: | :--- | :---: | :---: | :---: | :---: | :--- |
| **1** | **Hip (Coxa)** | $\theta_1^*$ | $0$ | $L_1$ | $+90^\circ\ (\frac{\pi}{2})$ | Swings leg forward/back; twists axis $90^\circ$ from vertical to horizontal. |
| **2** | **Foot (Tibia)** | $\theta_2^*$ | $0$ | $L_2$ | $0^\circ$ | Lifts foot up/down to control reach and ground clearance $z$. |

Using the standard DH Homogeneous Transformation Matrix for each link:

$$T_{i-1}^{i} = \begin{bmatrix} \cos\theta_i & -\sin\theta_i\cos\alpha_i & \sin\theta_i\sin\alpha_i & a_i\cos\theta_i \\ \sin\theta_i & \cos\theta_i\cos\alpha_i & -\cos\theta_i\sin\alpha_i & a_i\sin\theta_i \\ 0 & \sin\alpha_i & \cos\alpha_i & d_i \\ 0 & 0 & 0 & 1 \end{bmatrix}$$

Multiplying $T_0^2 = T_0^1(\theta_1) \cdot T_1^2(\theta_2)$ gives the **Forward Kinematics (FK)** of the foot tip $(x, y, z)$ in the Hip Frame:

$$\begin{aligned}
x(\theta_1, \theta_2) &= (L_1 + L_2 \cos\theta_2)\cos\theta_1 \\
y(\theta_1, \theta_2) &= (L_1 + L_2 \cos\theta_2)\sin\theta_1 \\
z(\theta_1, \theta_2) &= L_2 \sin\theta_2
\end{aligned}$$

And solving backwards for $(\theta_1, \theta_2)$ gives the **Inverse Kinematics (IK)**:
1. **Hip Yaw Angle:** $\theta_1 = \text{atan2}(y, x)$ &rarr; controls **horizontal stride $(x, y)$**.
2. **Foot Lift Angle:** $\theta_2 = \arcsin\left(\frac{z}{L_2}\right)$ &rarr; controls **vertical foot height $z$**.

---

### 3. Translating Kinematics into Gaits via Sinusoidal CPG

To make the robot walk smoothly at $50\text{ Hz}$ ($\Delta t = 20\text{ ms}$), we drive $\theta_1(t)$ and $\theta_2(t)$ using a **Central Pattern Generator (CPG)** in [`include/movements/dynamic-gaits.h`](../include/movements/dynamic-gaits.h) (`applyCpgFrame()`):

$$\begin{aligned}
\theta_{\text{hip}, i}(t) &= \theta_{\text{center}, i} + s_{\text{fwd}, i} \cdot d_i \cdot A_{\text{hip}} \sin(\Phi(t) + \phi_i) \\
\theta_{\text{foot}, i}(t) &= \theta_{\text{ground}, i} + s_{\text{lift}, i} \cdot A_{\text{lift}} \max\big(0,\ \cos(\Phi(t) + \phi_i)\big)
\end{aligned}$$

Why do we use $\sin()$ for the Hip and $\max(0, \cos())$ for the Foot?
* **Swing Phase ($\cos > 0$):** As $\sin(\phi)$ moves from $-1$ (back) to $+1$ (front), $\cos(\phi)$ is positive, lifting the foot smoothly into an arch through the air.
* **Stance Phase ($\cos \le 0$):** As $\sin(\phi)$ moves from $+1$ (front) to $-1$ (back), $\max(0, \cos(\phi)) = 0$, clamping the foot firmly on the floor so the hip pushes the robot's body forward!

---

#### Example Gait 1: Lion Acceleration Hunt Sprint (`runLionSprintGait`) — Pure Translation ($+v_x$)
1. **Coiling Phase:** Both front feet (`R3, L3`) flex by $45^\circ$ to lower the chest while all 4 hips rotate backward to load the legs like springs.
2. **Accelerating Rotary Gallop:** All 4 legs set thrust direction $d_i = +1$ (forward) with feline rotary phase offsets:
   $$\phi = \big[\phi_{\text{FR}} = 0,\ \phi_{\text{FL}} = 0.3\pi,\ \phi_{\text{RR}} = 1.3\pi,\ \phi_{\text{RL}} = \pi\big]$$
3. Across the sprint, oscillator frequency ramps continuously from $f = 1.2\text{ Hz} \to 3.4\text{ Hz}$ and stride amplitude widens from $26^\circ \to 42^\circ$, physically accelerating Sesame across the floor.

---

#### Example Gait 2: Zero-Radius Center Spin (`runSpinLeft` / `runSpinRight`) — Pure Rotation ($\pm\omega_z$)
To rotate around the robot's exact geometric center $(0,0)$ with zero translational drift ($v_x = 0, v_y = 0$), each foot must apply a **tangential velocity vector** $\mathbf{v}_i = \boldsymbol{\omega} \times \mathbf{r}_i$:
* For **Counter-Clockwise Spin (`spin_left`, $+\omega_z$):**
  * The **Right side legs (`FR`, `RR`)** drive **Forward** ($d_{\text{FR}} = +1, d_{\text{RR}} = +1$).
  * The **Left side legs (`FL`, `RL`)** drive **Backward** ($d_{\text{FL}} = -1, d_{\text{RL}} = -1$).
* Paired diagonally ($\phi = [0, \pi, \pi, 0]$), whenever `FR` pushes backward on the right side, `RL` pushes forward on the left side—creating a pure torque couple $\tau_z$ that spins Sesame cleanly in place around its center!

---

[← Back to the README](../README.md)
