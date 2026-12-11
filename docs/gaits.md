# 🏃 Gaits & Moves

[← Back to the README](../README.md)

Every move Coconut knows: walks, gaits, dances and emotion moves, with the command to trigger each one and the function that runs it. For *how* the smooth gaits are generated, see [Robotics Math](robotics-math.md#3-translating-kinematics-into-gaits-via-sinusoidal-cpg).

---

## 🏃 Gaits & Movement Reference

| Command | Function | Description |
| :--- | :--- | :--- |
| `forward` | `runWalkPose()` | Steady forward creep walk. |
| `backward` | `runWalkBackward()` | Reverse creep walk. |
| `left` / `right` | `runTurnLeft()` / `runTurnRight()` | Pivot turning in place. |
| `lion` | `runLionSprintGait()` | **50Hz CPG:** Low predator crouch & coil followed by an accelerating rotary gallop ($1.2\text{ Hz} \to 3.4\text{ Hz}$). |
| `cpg_trot` | `runCpgTrotGait()` | **50Hz CPG:** Ultra-smooth sinusoidal diagonal trot. |
| `spin_left` | `runSpinLeft()` | **50Hz CPG:** True zero-radius counter-clockwise rotation around body center $(0,0)$. |
| `spin_right` | `runSpinRight()` | **50Hz CPG:** True zero-radius clockwise rotation around body center $(0,0)$. |
| `vortex` | `runVortexSpin()` | **50Hz CPG:** Accelerating cyclone spin around body center. |
| `trot` | `runTrotGait()` | Fast 2-beat diagonal pair trot (`FR+RL` and `FL+RR`). |
| `bound` | `runBoundGait()` | Cheetah/bunny bound gait (`FR+FL` front pair vs `RR+RL` rear pair). |
| `pace` | `runPaceGait()` | Camel/bear ipsilateral pace gait (`FR+RR` right side vs `FL+RL` left side). |
| `crawl` | `runCrawlGait()` | 4-beat high-clearance static wave terrain crawl (`RL -> FL -> RR -> FR`). |
| `strafe_left` | `runStrafeLeft()` | Omnidirectional sideways translation left. |
| `strafe_right` | `runStrafeRight()` | Omnidirectional sideways translation right. |
| `balance` | `runBalancePose()` | 3-Axis Spot-style Pitch, Roll, and Yaw torso gimbal showcase. |
| `moonwalk` | `runMoonwalk()` | Smooth backward gliding dance. |
| `prowl` | `runProwlGait()` | Low stealth crouch creep. |
| `wiggle` | `runWigglePose()` | Play-bow with happy puppy butt & tail waggle. |
| `twist` | `runTwistPose()` | Rhythmic body roll & torso twist. |
| `bounce` | `runBouncePose()` | Excited 4-legged pronk hop onto toes. |
| `happy` · `sad` · `angry` · `scared` · `love` · `curious` · `sleepy` · `surprised` · `shy` | `runHappyPose()` … (`include/movements/emotions.h`) | **Emotion moves**: a face plus a short body performance (bounces and a wagging bottom, a slow sigh, stomping, trembling, swaying, a head tilt, nodding off, a startled look). Each is a table of keyframes, played as slow glides. `shy` is yours to write. Also in the Poses tab, and alive mode picks some at random. |
| `party` | `runPartyGait()` | **🥥 Coconut Party:** bounce → spin left → hip shimmy → spin right → butt wiggle → bow (×2). The "Hey Coconut" fun gait. |
| `army_crawl` | `runArmyCrawlGait()` | **50Hz CPG:** low belly crawl, body 32° down, short careful steps. |
| `ripple` | `runRippleGait()` | **50Hz CPG:** one leg at a time (FR → RR → FL → RL) with a sharp lift pulse. |
| `tiptoe` | `runTiptoeGait()` | **50Hz CPG:** tiny quick sneaky steps at 3.4 Hz. |
| `limp` | `runLimpGait()` | Comedy injured-puppy limp: rear-left leg barely moves, body dips when it bears weight. |
| `zombie` | `runZombieGait()` | Slow 0.8 Hz lurch, nose down, uneven timing, random freezes. |
| `salsa` | `runSalsaGait()` | In-place dance: body rolls left/right on the beat with hip twists, accent every 3rd beat. |
| `sprinkler` | `runSprinklerDance()` | Six clicky turn steps right with pauses, then one smooth spin back left (×2). |
| `come` | `runComeHomeMode()` | **📍 Wi-Fi homing:** spin-scan the signal of the phone/controller, walk toward the strongest heading, repeat until arrived. |
| `stand` | `runStandPose(1)` | Return to default neutral standing posture. |
| `rest` | `runRestPose()` | Lie down flat (all servos at 90°). |

---

[← Back to the README](../README.md)
