// PROPERTY TESTS for the Studio's Kinematics tab (the maths in include/studio/studio-page.h).
//   node tools/property_tests/kinematics.test.js
// It cuts the real fk()/ik() code out of the page and runs it here, no browser needed.
// Each rule is tried on thousands of random legs, joint angles and target points.
const fs = require('fs');
const vm = require('vm');
const path = require('path');

const root = path.join(__dirname, '..', '..');
const page = fs.readFileSync(path.join(root, 'include/studio/studio-page.h'), 'utf8');
const cfg = fs.readFileSync(path.join(root, 'include/config.h'), 'utf8');
const mov = fs.readFileSync(path.join(root, 'include/movements/movement-common.h'), 'utf8');

// the real joint limits and servo channel names, read from the firmware so the test cannot drift from it
const arr = n => cfg.match(new RegExp(n + '\\[8\\]\\s*=\\s*\\{([^}]*)\\}'))[1].split(',').map(Number);
const FOOT_MAX = Number(cfg.match(/#define STUDIO_FOOT_LIFT_MAX\s+(\d+)/)[1]);
const smin = arr('servoMinAngle').map((v, i) => (i === 5 || i === 7) ? 180 - FOOT_MAX : v);
const smax = arr('servoMaxAngle').map((v, i) => (i === 4 || i === 6) ? FOOT_MAX : v);
const channel = {};
for (const m of mov.matchAll(/^\s*([RL][1-4])\s*=\s*(\d)/gm)) channel[m[1]] = Number(m[2]);

const a = page.indexOf('const KDIM'), b = page.indexOf('function kinSolve');
if (a < 0 || b < 0) { console.log('FAIL   could not find the kinematics code in studio-page.h'); process.exit(1); }
const ctx = vm.createContext({ localStorage: { getItem: () => null }, INFO: { limits: { min: smin, max: smax, footLiftMax: FOOT_MAX } } });
const K = vm.runInContext(page.slice(a, b) + '\n;({fk, ik, KLEGS, KDIM, t1FromServo, servoFromT1, t2FromServo, servoFromT2, kLimits})', ctx);
const legs = Object.entries(K.KLEGS);

let seed = 12345;                                   // seeded random numbers: same run, same cases
const rnd = () => { seed |= 0; seed = seed + 0x6D2B79F5 | 0; let t = Math.imul(seed ^ seed >>> 15, 1 | seed); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
const between = (lo, hi) => lo + (hi - lo) * rnd();
const pick = list => list[Math.floor(rnd() * list.length)];
const angDiff = (x, y) => Math.abs(((x - y + 540) % 360) - 180);     // difference of two angles, mod 360
const near = (x, y, eps = 1e-6) => Math.abs(x - y) <= eps;

let fails = 0;
function prop(name, guards, cases, fn) {
  let why = '';
  for (let i = 0; i < cases && !why; i++) why = fn(i) || '';
  if (why) { fails++; console.log(`FAIL   ${name}\n         ${why}\n         guards: ${guards}`); }
  else console.log(`PASS   ${name.padEnd(30)} ${cases} cases   guards: ${guards}`);
}

prop('ik_undoes_fk', 'the angles the IK gives, put into the FK, give the foot position back (and the reverse)', 3000, () => {
  const [name, lg] = pick(legs), lim = K.kLimits(lg);
  const t1 = between(lim.t1min, lim.t1max), t2 = between(lim.t2min, lim.t2max);
  const f = K.fk(lg, t1, t2).foot, i = K.ik(lg, f[0], f[1], f[2]);
  if (angDiff(i.t1, t1) > 1e-6 || !near(i.t2, t2) || i.miss > 1e-6)
    return `${name}: joints (${t1.toFixed(2)}, ${t2.toFixed(2)}) -> foot [${f.map(v => v.toFixed(1))}] -> IK gave (${i.t1.toFixed(2)}, ${i.t2.toFixed(2)}), miss ${i.miss.toExponential(1)}`;
});

prop('ik_miss_tells_the_truth', 'when a target is out of reach, the "miss" shown is the real distance from the foot to the target', 3000, () => {
  const [name, lg] = pick(legs);
  const p = [between(-150, 150), between(-150, 150), between(-100, 60)];
  const i = K.ik(lg, p[0], p[1], p[2]), f = K.fk(lg, i.t1, i.t2).foot;
  const dist = Math.hypot(f[0] - p[0], f[1] - p[1], f[2] - p[2]);
  if (!near(dist, i.miss, 1e-6) || !isFinite(i.t1) || !isFinite(i.t2))
    return `${name}: target [${p.map(v => v.toFixed(1))}]: IK says miss ${i.miss.toFixed(4)} but the foot really ends ${dist.toFixed(4)} away`;
});

prop('left_and_right_legs_mirror', 'the robot\'s mirror rule (right angle = 180 - left angle) puts the right foot exactly opposite the left', 3000, () => {
  const pair = pick([['FL', 'FR'], ['BL', 'BR']]), L = K.KLEGS[pair[0]], R = K.KLEGS[pair[1]];
  const hip = Math.round(between(0, 180)), foot = Math.round(between(0, 180));
  const fl = K.fk(L, K.t1FromServo(L, hip), K.t2FromServo(L, foot)).foot;
  const fr = K.fk(R, K.t1FromServo(R, 180 - hip), K.t2FromServo(R, 180 - foot)).foot;
  if (!near(fl[0], fr[0]) || !near(fl[1], -fr[1]) || !near(fl[2], fr[2]))
    return `${pair}: servo hip ${hip} foot ${foot}: left foot [${fl.map(v => v.toFixed(1))}] vs right foot [${fr.map(v => v.toFixed(1))}] are not mirror images`;
});

prop('servo_angle_round_trip', 'joint angle -> servo angle -> joint angle loses nothing', 1000, () => {
  const [name, lg] = pick(legs), s = Math.round(between(0, 180));
  if (!near(K.servoFromT1(lg, K.t1FromServo(lg, s)), s) || !near(K.servoFromT2(lg, K.t2FromServo(lg, s)), s))
    return `${name}: servo ${s} does not survive the round trip`;
});

prop('down_means_down', 'the servo value the firmware calls "down" (0 for R4 / L3, 180 for R3 / L4) hangs the foot straight below the knee', 1,
  () => {
    for (const [name, lg] of legs) {
      const down = lg.down0 ? 0 : 180;
      const f = K.fk(lg, 45, K.t2FromServo(lg, down));
      if (!near(f.foot[2], -K.KDIM.L2, 1e-6) || !near(f.r, K.KDIM.L1, 1e-6)) return `${name}: servo ${down} should hang straight down but the foot is at z=${f.foot[2].toFixed(1)}, radius ${f.r.toFixed(1)}`;
    }
  });

prop('legs_use_the_right_servos', 'each leg in the Kinematics tab drives the servo channels the firmware gives that leg (R1=0 ... L4=7)', 1, () => {
  const used = new Set();
  for (const [name, lg] of legs) {
    if (channel[lg.hn] !== lg.hip) return `${name}: the page says hip ${lg.hn} is channel ${lg.hip}, the firmware says ${channel[lg.hn]}`;
    if (channel[lg.fn] !== lg.foot) return `${name}: the page says foot ${lg.fn} is channel ${lg.foot}, the firmware says ${channel[lg.fn]}`;
    if ((lg.fn[0] === 'L') !== lg.L || (lg.hn[0] === 'L') !== lg.L) return `${name}: left/right flag disagrees with the servo names`;
    if (used.has(lg.hip) || used.has(lg.foot)) return `${name}: a servo channel is used by two legs`;
    used.add(lg.hip); used.add(lg.foot);
  }
  if (used.size !== 8) return `only ${used.size} of the 8 servos are covered`;
});

console.log(fails ? `\n${fails} FAILED` : '');
process.exit(fails ? 1 : 0);
