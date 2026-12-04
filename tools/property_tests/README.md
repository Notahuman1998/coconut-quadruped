# Property tests: rules the robot must never break

```bash
tools/property_tests/run.sh        # laptop only, no robot, a few seconds
```
Green `PASS` lines mean every rule held on hundreds of random cases.

## What is a property test?

An ordinary test checks a few **examples** you thought of: *"waking up at angle 90 writes pulse 1450"*.

A **property test** states a **rule that must be true for every input**, then lets the computer try hundreds of **random** inputs to break it: *"whatever angle anyone asks for, the pulse never goes above 2400 µs"*.

1. **Invent** a random input (an angle, a pose, a piece of text, a start position).
2. **Run** the robot's real code on it.
3. **Check the rule.** If it breaks, the test prints the case and a seed, so you can replay it.

When a rule breaks, the runner also **shrinks** the case: it starts with small cases and retries the failing seed with smaller ones, so you see the smallest example that fails.

```
FAIL   wake_is_gentle
         channels 4 and 5 were switched on only 0 ms apart (need >= 60)
         guards: all 8 servos switched on at once = current spike that reset the brain
         replay: props wake_is_gentle --seed 1000 --size 1
```

**Why this suits our robot:** the bugs we hit were **silent**. There was no error, only a servo that died days later. And they hid in corners nobody typed in. The very first run of these tests found that `zombie`, `tiptoe`, `drunk` and `salsa` slam their feet when started from rest. We had only ever tried them from standing.

## What is real and what is fake

The robot's **real** code runs: `servo-controller.h`, `movements/`, `studio/`. Only two things are fake: the servo-driver chip (`shim/Adafruit_PWMServoDriver.h` just writes down every pulse with its time) and the clock (virtual, so nothing waits). The one physical assumption is that an MG90S turns at most ~600°/s (12° per 20 ms step).

## The bugs, and the rule that now guards each

| Bug from this project | Test | The rule |
| --- | --- | --- |
| R3/R4 over-driven by a 732–2929 µs pulse range | `pulses_stay_in_safe_range`, `pulse_follows_the_angle` | any angle, any trim: pulse stays inside 500–2400 µs and follows a straight line |
| 8 servos switched on at once reset the brain; waking jumped to 90°; commands while relaxed | `wake_is_gentle` | after a relax: wake once, feet first, ≥60 ms apart, each servo at its last angle |
| Instant jumps slammed the feet into the floor (R4 / L3 broke) | `glides_are_smooth`, `no_ground_hits`, `stand_up_is_a_glide` | a glide eases, never reverses or overshoots; no safe move drops a foot ≥45° onto the floor |
| The Studio must be safe whatever it is sent | `studio_guards_hold`, `studio_glide_is_guarded`, `studio_playback_is_gentle` | garbage text still gives a move inside every limit; nonsense poses and 0 ms requests still glide |
| Hard gaits on controller buttons | `pad_map_only_safe_commands`, `pad_commands_fit_their_slot` | a button only gets an allowed command; save → load is lossless; names fit their slot |
| The energetic 3-leg wave; the 180° end-stop | `wave_only_moves_the_foot` | only the foot swings, hips stay still, nothing above `WAVE_TOP`, from any start pose |
| 8 copies of the stand pose | `config_is_sane` | `STAND_POSE` is the only truth; guard numbers are safe |
| A button on the screen's SCL pin | `no_pin_used_twice` | no GPIO has two jobs |
| Kinematics tab (frames, joints, IK) | `kinematics.test.js` (6 tests) | IK undoes FK; "miss" is the real distance; left/right legs mirror; "down" hangs straight down; legs use the right servos |
| New emotion moves could be too fast, fold the body too low or not stop when cancelled | `emotions_are_gentle` | every emotion glides at servo speed, ends standing, and stops promptly when cancelled |
| A button sends a name the robot does not know | `wiring.py` | every command that anything can send has a handler in the dispatcher |

## Known issues (red on purpose)

Three rules are **not true yet**. They are marked `KNOWN`, so the suite stays green but the problems stay visible:

| Known issue | What is wrong | How to fix it |
| --- | --- | --- |
| `safe_moves_that_slam` | `sprinkler` drops a lifted foot 48° every click. `salsa`, `tiptoe`, `zombie`, `drunk` apply their first frame instantly, which slams from rest | glide into the first frame: `runStandPose(0);` at the top of the gait. `sprinkler` needs its steps glided |
| `feet_not_on_end_stops` | all four feet stand at the very end of their pulse range (R4 / L3 at 0° = 580 µs, R3 / L4 at 180° = 2320 µs), right next to the servo's internal stop | stand a few degrees off it (`STAND_POSE` plus a subtrim). Test on the robot first |
| `glides_not_faster_than_servo` | the stand-up from rest (13°/step) and the wave entry (17°/step) ask for more than the ~12°/step a servo can do. The comment in `glideMsFor()` promises 600 ms for 180° but the formula gives 450 | decide: fix the formula or the comment; slow the wave entry |

When you fix one, the runner prints `FIXED`: delete it from the `KNOWN` list (`KNOWN_GROUND_HITS` in `props.cpp` for the first one).

## What property tests can NOT catch

They need a computer, so they cannot see: Bluetooth reconnect races (the Stadia freeze needed a real radio), current spikes and brown-outs (only the *software side* of the wake-up is tested), torn solder joints and weak servo gears, Wi-Fi/Bluetooth sharing one radio, the real room noise for the microphone, and the power-on code in `src/main.cpp` (it is tested through the glide it uses, `smoothMoveServosTo`).

## Do the tests really catch bugs?

```bash
python3 tools/property_tests/mutants.py
```
It puts 23 of our old bugs back, one at a time, **in a temporary copy** of the project (your files are never touched), and checks that a test turns red. `CAUGHT` is good. `ESCAPED` would be a hole in the tests. This is called *mutation testing*.

## Add your own rule

In `props.cpp`, copy this and add one line to the `PROPS` list at the bottom:

```cpp
static std::string propMine(Rng& r, int size) {
  for (int i = 0; i < size * 4; i++) {
    int x = r.range(0, 180);                 // 1. invent an input
    // ... call the robot's real code with x ...
    if (/* the rule is broken */ false) return fmt("x=%d broke the rule", x);   // 3. say what went wrong
  }
  return "";                                  // "" means the rule held
}
// in PROPS:  {"my_rule", "which bug it guards", propMine, 30, false},
```
`size` grows from 1 up to the number in the list as the cases go on. If you allow a **new command on the controller buttons**, `no_ground_hits` will fail until you add it to its `SAFE` list. That is on purpose.
