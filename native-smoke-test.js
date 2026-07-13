const { spawn } = require('child_process');
const path = require('path');
const exe = path.resolve('native', 'build', 'LiveVocalNative_artefacts', 'Release', 'LiveVocalNative.exe');

if (!require('fs').existsSync(exe)) {
  console.error('Native executable not found:', exe);
  process.exit(1);
}

const proc = spawn(exe, [], { stdio: ['pipe', 'pipe', 'pipe'] });
let buffer = '';
const pending = new Map();
let nextId = 1;

function send(command, payload = {}) {
  return new Promise((resolve, reject) => {
    const id = nextId++;
    pending.set(id, { resolve, reject });
    proc.stdin.write(JSON.stringify({ id, command, payload }) + '\n');
    const timer = setTimeout(() => {
      if (pending.has(id)) {
        pending.delete(id);
        reject(new Error(`timeout ${command}`));
      }
    }, 5000);
    pending.get(id).timer = timer;
  });
}

function cleanup(code = 0) {
  if (!proc.killed) proc.kill();
  process.exit(code);
}

proc.stdout.on('data', (data) => {
  buffer += data.toString();
  let idx;
  while ((idx = buffer.indexOf('\n')) >= 0) {
    const line = buffer.slice(0, idx).trim();
    buffer = buffer.slice(idx + 1);
    if (!line) continue;
    try {
      const msg = JSON.parse(line);
      if (msg.event === 'ready') {
        console.log('READY', msg);
        runTests().catch((err) => {
          console.error('TEST-ERROR', err);
          cleanup(1);
        });
        continue;
      }
      if (msg.id && pending.has(msg.id)) {
        const item = pending.get(msg.id);
        clearTimeout(item.timer);
        pending.delete(msg.id);
        if (msg.ok) item.resolve(msg.data); else item.reject(new Error(msg.error || 'native error'));
      }
    } catch (err) {
      console.error('PARSE-ERROR', line, err);
    }
  }
});

proc.stderr.on('data', (data) => {
  process.stderr.write(`NATIVE-ERR: ${data.toString()}`);
});

proc.on('exit', (code) => {
  console.log('NATIVE EXIT', code);
  process.exit(code || 0);
});

async function runTests() {
  console.log('TEST start');
  const devices = await send('listAudioDevices');
  console.log('DEVICES types', devices?.types?.length ?? 0);
  console.log('DEVICES sample', JSON.stringify(devices?.types?.slice(0, 3), null, 2));
  const settings = await send('getAudioSettings');
  console.log('SETTINGS', settings);
  const refresh = await send('refreshDevices');
  console.log('REFRESH types', refresh?.types?.length ?? 0);
  await send('testAudio', { action: 'start' });
  console.log('TEST-AUDIO started');
  await new Promise((resolve) => setTimeout(resolve, 1000));
  await send('testAudio', { action: 'stop' });
  console.log('TEST-AUDIO stopped');
  await send('shutdown');
  cleanup(0);
}
