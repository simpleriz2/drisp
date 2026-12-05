const { app } = require('electron');
const { spawnSync } = require('node:child_process');
const { linkSync, mkdtempSync, rmSync, statSync } = require('node:fs');
const { dirname, join } = require('node:path');

function ffmpeg(args) {
  const result = spawnSync('ffmpeg', ['-nostdin', '-v', 'error', ...args], { stdio: 'inherit' });
  if (result.error) throw result.error;
  if (result.status !== 0) throw new Error('FFmpeg failed');
}

function denoise(moduleDir, workDir, input, output) {
  const decoded = join(workDir, 'input.pcm');
  const filtered = join(workDir, 'filtered.pcm');
  const pcm = ['-f', 's16le', '-ar', '48000', '-ac', '1'];
  ffmpeg(['-i', input, '-map', '0:a:0', ...pcm, decoded]);
  if (statSync(decoded).size === 0) throw new Error('Input contains no audio samples');

  // Keep the module loaded through teardown and use its exported native API.
  const modulePath = join(moduleDir, 'discord_krisp.node');
  require(modulePath);
  require(join(workDir, 'bridge.node'))(modulePath, decoded, filtered);

  const outputDir = mkdtempSync(join(dirname(output), '.drisp-'));
  try {
    const wave = join(outputDir, 'filtered.wav');
    ffmpeg([...pcm, '-i', filtered, '-c:a', 'pcm_s16le', wave]);
    linkSync(wave, output);
  } finally {
    rmSync(outputDir, { recursive: true, force: true });
  }
}

app.whenReady().then(() => {
  try {
    denoise(...process.argv.slice(-4));
    app.exit(0);
  } catch (error) {
    console.error(error.message);
    app.exit(1);
  }
});
