// Optional AVR CPU smoke test using avr8js 0.21.0. The USB bus is not simulated.
// Exercise real AVR instructions, Timer0, pin samples and persistent EEPROM.
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { execFileSync } = require("node:child_process");
const { CPU, AVRTimer, AVREEPROM, EEPROMMemoryBackend,
        timer0Config, avrInstruction } = require("avr8js");

const build = path.join(__dirname, "../build");
const names = execFileSync("avr-nm", [path.join(build, "dual.elf")], {encoding:"utf8"});
const symbols = Object.fromEntries([...names.matchAll(/^0080([0-9a-f]{4})\s+\w\s+(\w+)$/gm)]
    .map(m => [m[2], parseInt(m[1],16)]));
for (const s of ["ticks", "USB_Device_ControlEndpointSize", "USB_IsInitialized", "report"])
    assert.ok(symbols[s], "Missing " + s);

const program = new Uint16Array(16384);
const bytes = new Uint8Array(program.buffer);
const records = fs.readFileSync(path.join(build, "kade-quest-dual-atmega32u2.hex"),"ascii");
for (const line of records.trim().split(/\r?\n/)) {
    const b = Buffer.from(line.slice(1),"hex");
    if (b[3] === 0) bytes.set(b.subarray(4,-1),b.readUInt16BE(1));
}
const eeprom = new EEPROMMemoryBackend(1024);
const cpuHz = 16000000;
let mcu;
const timeMs = () => mcu.cycles / (cpuHz / 1000);
const ticks = () => mcu.dataView.getUint16(symbols.ticks,true);
const ep0 = () => mcu.data[symbols.USB_Device_ControlEndpointSize];
const usbOn = () => Boolean(mcu.data[symbols.USB_IsInitialized]) && !(mcu.data[0xe0] & 1);
const report = i => mcu.data[symbols.report + i];
function advance(ms) {
    const end = mcu.cycles + ms * (cpuHz / 1000);
    while (mcu.cycles < end) {
        avrInstruction(mcu);
        mcu.tick();
    }
}
function press(b = 0, c = 0, d = 0) {
    mcu.data[0x23] = ~b;
    mcu.data[0x26] = ~c;
    mcu.data[0x29] = ~d;
    advance(10);
}
function boot(size) {
    mcu = new CPU(program, 1024);
    new AVRTimer(mcu, {...timer0Config, compAInterrupt: 19 * 2});
    new AVREEPROM(mcu, eeprom);
    mcu.readHooks[0x49] = () => mcu.data[0x49] | 1; // PLL lock
    mcu.readHooks[0xee] = () => 0x80; // allow endpoint allocation
    press();
    assert.ok(Math.abs(ticks() - timeMs()) < 2, "Timer0 timing");
    assert.ok(usbOn(), "USB initialisation");
    assert.equal(ep0(),size);
}
function change(size) {
    press(8); // PB3 = Pause
    advance(2985);
    assert.ok(usbOn());
    advance(80);
    assert.ok(!usbOn(), "Expected USB detach");
    advance(700);
    assert.ok(usbOn(), "Expected USB restart");
    assert.equal(ep0(),size);
    press();
    assert.equal(report(1),0);
    assert.equal(report(2),size === 64 ? 8 : 0);
}
boot(64);
press(2,16); // both flippers
assert.equal(report(0),0xc0);
press(8,0,128);
assert.equal(report(0),2); // shifted Pause
press();
press(8);
press();
assert.equal(report(1),8); // Start
advance(80);
assert.equal(report(1),0);
change(32);
boot(32); // preserve EEPROM on simulated power cycle
press(16);
assert.equal(report(2),37); // 8
press(16,0,128);
assert.equal(report(2),34); // 5
press();
change(64);
boot(64);
assert.ok(eeprom.memory.slice(0,1022).every(b=>b === 255));
console.log("PASS: AVR CPU, pins, Timer0, reports, both detach/restart paths and EEPROM power cycles.");
