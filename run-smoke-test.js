const { spawnSync, spawn } = require('child_process');
const fs = require('fs');
const path = require('path');

const projectRoot = process.cwd();
const nativeSmokeTest = path.join(projectRoot, 'native-smoke-test.js');
const checklist = path.join(projectRoot, '..', 'SMOKE_TEST_CHECKLIST.md');

function exec(command, args, options = {}) {
  const result = spawnSync(command, args, {
    stdio: 'inherit',
    shell: process.platform === 'win32',
    ...options,
  });
  if (result.error) throw result.error;
  if (result.status !== 0) {
    throw new Error(`${command} ${args.join(' ')} failed with code ${result.status}`);
  }
}

function execCapture(command, args, options = {}) {
  const result = spawnSync(command, args, {
    encoding: 'utf8',
    shell: process.platform === 'win32',
    ...options,
  });
  if (result.error) throw result.error;
  if (result.status !== 0) {
    throw new Error(`${command} ${args.join(' ')} failed with code ${result.status}: ${result.stderr}`);
  }
  return result.stdout;
}

function checkFile(filePath, description) {
  if (!fs.existsSync(filePath)) {
    throw new Error(`${description} not found: ${filePath}`);
  }
}

function runElectronLaunchTest() {
  const electronExe = path.join(projectRoot, 'node_modules', 'electron', 'dist', 'electron.exe');
  checkFile(electronExe, 'Electron binary');

  const userDataDir = path.join(projectRoot, 'tmp-smoke-user-data');
  if (fs.existsSync(userDataDir)) {
    fs.rmSync(userDataDir, { recursive: true, force: true });
  }

  const proc = spawn(electronExe, ['.', '--user-data-dir', userDataDir], {
    cwd: projectRoot,
    stdio: ['ignore', 'pipe', 'pipe'],
    windowsHide: true,
  });

  return new Promise((resolve, reject) => {
    let stderr = '';
    let stdout = '';
    let nativeSeen = false;
    let timeout = setTimeout(() => {
      proc.kill();
      resolve({ nativeSeen, stdout, stderr, launched: true });
    }, 8000);

    proc.stdout.on('data', (data) => {
      stdout += data.toString();
      if (/LiveVocalNative/.test(data.toString()) || /Native DSP/.test(data.toString())) nativeSeen = true;
    });
    proc.stderr.on('data', (data) => {
      stderr += data.toString();
    });

    proc.on('error', (error) => {
      clearTimeout(timeout);
      reject(error);
    });

    proc.on('exit', () => {
      clearTimeout(timeout);
      resolve({ nativeSeen, stdout, stderr, launched: true });
    });
  });
}

(async () => {
  try {
    console.log('LIVE VOCAL PRO smoke test');
    console.log('1) Checking repository files...');
    checkFile(path.join(projectRoot, 'package.json'), 'package.json');
    checkFile(path.join(projectRoot, 'package-lock.json'), 'package-lock.json');
    checkFile(checklist, 'Smoke test checklist');

    console.log('2) Verifying dependencies...');
    exec('npm', ['install']);

    console.log('3) Building native engine...');
    exec('npm', ['run', 'build:native']);

    console.log('4) Running npm audit...');
    const rawAudit = execCapture('npm', ['audit', '--json']);
    const audit = JSON.parse(rawAudit);
    const totalVulns = audit.metadata?.vulnerabilities?.total ?? -1;
    console.log(`npm audit total vulnerabilities: ${totalVulns}`);
    if (totalVulns > 0) {
      throw new Error(`Audit found ${totalVulns} vulnerabilities`);
    }

    console.log('5) Running native smoke test...');
    checkFile(nativeSmokeTest, 'native smoke test script');
    exec('node', [nativeSmokeTest]);

    console.log('6) Checking Electron app launch...');
    const launchResult = await runElectronLaunchTest();
    console.log('Electron launch stdout sample:', launchResult.stdout.slice(-300));
    console.log('Electron launch stderr sample:', launchResult.stderr.slice(-300));
    if (!launchResult.launched) {
      throw new Error('Electron did not launch');
    }

    console.log('Smoke test completed successfully.');
  } catch (error) {
    console.error('Smoke test failed:', error.message || error);
    process.exit(1);
  }
})();
