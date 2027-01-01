// SPDX-License-Identifier: GPL-2.0-or-later
// Run TCC's PWM classes against memory only. There is no host sysfs fallback.
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { stripTypeScriptTypes } from 'node:module';
import { runInNewContext } from 'node:vm';

const header = readFileSync('driver/gigaclevo.h', 'utf8');
const hwmon = '/mock/hwmon';
const control = '/sys/bus/platform/devices/tuxedo_fan_control/';
const tree = { [hwmon]: {}, [control]: {status: 'mode=auto'} };
const values = { RPM: [3000, 2400], MAX_RPM: [6000, 6000], TEMPERATURE: [53000, 41000],
    LABEL: ['cpu', 'gpu'], DUTY: [128, 100], ENABLE: [2, 2] };
for (const [, group, file, kind, i] of header.matchAll(/^GC_(SENSOR|CONTROL)\((\w+), GC_(\w+), ([01])\);/gm)) {
    assert(header.includes('GC_ATTR(' + file + ')'));
    tree[group === 'CONTROL' ? control : hwmon][file] = values[kind][i];
}
class FanControlBaseClass {
    constructor(tccd) { this.tccd = tccd; }
    setFan(i, logic) { this.fans.set(i, logic); }
    async getFans() { return this.fans; }
    getPropertyInteger(path, name, suffix) {
        const file = name + suffix;
        assert(Object.hasOwn(tree[path], file), file);
        return { readValueNTA: async () => tree[path][file],
            writeValueA: async value => { tree[path][file] = value; } };
    }
    getPropertyString(...args) { return this.getPropertyInteger(...args); }
}
const code = ['Hwmon', 'Pwm'].map(name => {
    const source = readFileSync('.build/FanControl' + name + '.ts', 'utf8');
    return stripTypeScriptTypes(source).replace(/^import .*$/gm, '').replace('export class', 'class');
}).join('\n');
const Pwm = runInNewContext(code + '\nFanControlPwm', {
    FanControlBaseClass, FAN_LOGIC: { CPU: 'cpu', GPU: 'gpu' },
    getHwmonPathWithName: async name => header.includes('dev, "' + name + '"') ? hwmon : '',
    fs: { promises: { readdir: async path => Object.keys(tree[path]),
        access: async path => assert(tree[path]) } },
});
const api = new Pwm({dbusData: {}});
assert.deepEqual([...await api.checkAvailable()], [true, true]);
await api.initFanControl(true, true);
assert.equal(await api.getNumberFans(), 2);
assert(await api.mapLogicToFans(2, true));
assert.deepEqual([...api.fans.values()], ['cpu', 'gpu']);
for (const i of [0, 1]) {
    assert.equal(await api.getFanTemperature(i), [53, 41][i]);
    assert.equal(await api.getFanSpeedPercent(i), [50, 40][i]);
    assert.equal(await api.getFanSpeedRPM(i), -1);
    const key = 'fan' + (i + 1) + '_pwm';
    assert.equal(tree[control][key + '_enable'], 1);
    await api.writeFanSpeed(i, [60, 80][i]);
    assert.equal(tree[control][key], [153, 204][i]);
}
await api.exit();
assert.equal(tree[control].fan1_pwm_enable, 2);
assert.equal(tree[control].fan2_pwm_enable, 2);
console.log('TCC PWM OK');
