const http = require('http');
const fs = require('fs');
const path = require('path');
const { spawn } = require('child_process');

const PORT = 3456;
const WORKSPACE_DIR = __dirname;
const PROJECTS_DIR = path.join(WORKSPACE_DIR, 'projects');
const BUILD_DIR = path.join(WORKSPACE_DIR, 'build');
const PUBLIC_DIR = path.join(WORKSPACE_DIR, 'public');

if (!fs.existsSync(PROJECTS_DIR)) fs.mkdirSync(PROJECTS_DIR, { recursive: true });
if (!fs.existsSync(BUILD_DIR)) fs.mkdirSync(BUILD_DIR, { recursive: true });

const MIME_TYPES = {
  '.html': 'text/html; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.js': 'application/javascript; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
};

function sendJson(res, status, data) {
  res.writeHead(status, { 'Content-Type': 'application/json; charset=utf-8' });
  res.end(JSON.stringify(data));
}

function readBody(req) {
  return new Promise((resolve, reject) => {
    let body = '';
    req.on('data', chunk => {
      body += chunk;
      if (body.length > 2 * 1024 * 1024) {
        reject(new Error('Payload too large'));
      }
    });
    req.on('end', () => {
      try {
        resolve(body ? JSON.parse(body) : {});
      } catch (e) {
        reject(e);
      }
    });
    req.on('error', reject);
  });
}

function runProcess(cmd, args, options = {}, stdinData = '') {
  return new Promise((resolve) => {
    const start = Date.now();
    const proc = spawn(cmd, args, { ...options, windowsHide: true });
    let stdout = '';
    let stderr = '';
    let killed = false;

    const timer = setTimeout(() => {
      killed = true;
      proc.kill('SIGKILL');
    }, options.timeout || 8000);

    if (stdinData && proc.stdin) {
      proc.stdin.write(stdinData);
      proc.stdin.end();
    } else if (proc.stdin) {
      proc.stdin.end();
    }

    proc.stdout.on('data', d => { stdout += d.toString(); });
    proc.stderr.on('data', d => { stderr += d.toString(); });

    proc.on('close', code => {
      clearTimeout(timer);
      resolve({
        code: killed ? -1 : code,
        stdout,
        stderr: killed ? stderr + '\n[Tempo limite excedido: 8s]' : stderr,
        durationMs: Date.now() - start,
      });
    });

    proc.on('error', err => {
      clearTimeout(timer);
      resolve({
        code: -1,
        stdout,
        stderr: err.message,
        durationMs: Date.now() - start,
      });
    });
  });
}

const server = http.createServer(async (req, res) => {
  const urlPath = req.url.split('?')[0];

  // API: List files in projects/
  if (req.method === 'GET' && urlPath === '/api/files') {
    const files = fs.readdirSync(PROJECTS_DIR).filter(f => f.endsWith('.c') || f.endsWith('.h'));
    return sendJson(res, 200, { files });
  }

  // API: Read file
  if (req.method === 'GET' && urlPath.startsWith('/api/files/')) {
    const name = path.basename(decodeURIComponent(urlPath.replace('/api/files/', '')));
    const filePath = path.join(PROJECTS_DIR, name);
    if (!fs.existsSync(filePath)) return sendJson(res, 404, { error: 'Arquivo não encontrado' });
    return sendJson(res, 200, { name, content: fs.readFileSync(filePath, 'utf8') });
  }

  // API: Save file
  if (req.method === 'POST' && urlPath === '/api/files') {
    try {
      const { name, content } = await readBody(req);
      const safeName = path.basename(name || 'main.c').replace(/[^a-zA-Z0-9_.-]/g, '_');
      const finalName = safeName.endsWith('.c') || safeName.endsWith('.h') ? safeName : `${safeName}.c`;
      fs.writeFileSync(path.join(PROJECTS_DIR, finalName), content || '', 'utf8');
      return sendJson(res, 200, { ok: true, name: finalName });
    } catch (e) {
      return sendJson(res, 400, { error: e.message });
    }
  }

  // API: Compile & Run C code
  if (req.method === 'POST' && urlPath === '/api/compile') {
    try {
      const { filename = 'main.c', code = '', stdin = '', run = true } = await readBody(req);
      const safeName = path.basename(filename).replace(/[^a-zA-Z0-9_.-]/g, '_');
      const baseName = safeName.replace(/\.c$/i, '') || 'program';
      const srcPath = path.join(BUILD_DIR, `${baseName}.c`);
      const exePath = path.join(BUILD_DIR, `${baseName}.exe`);

      fs.writeFileSync(srcPath, code, 'utf8');

      const compileResult = await runProcess('gcc', [
        srcPath,
        '-o', exePath,
        '-I', BUILD_DIR,
        '-I', PROJECTS_DIR,
        '-Wall',
        '-Wextra',
      ], { cwd: BUILD_DIR, timeout: 10000 });

      if (compileResult.code !== 0) {
        return sendJson(res, 200, {
          compiled: false,
          exePath: null,
          compileStdout: compileResult.stdout,
          compileStderr: compileResult.stderr,
          compileTimeMs: compileResult.durationMs,
          runResult: null,
        });
      }

      let runResult = null;
      if (run) {
        runResult = await runProcess(exePath, [], { cwd: BUILD_DIR, timeout: 8000 }, stdin);
      }

      return sendJson(res, 200, {
        compiled: true,
        exePath,
        exeName: `${baseName}.exe`,
        compileStdout: compileResult.stdout,
        compileStderr: compileResult.stderr,
        compileTimeMs: compileResult.durationMs,
        runResult,
      });
    } catch (e) {
      return sendJson(res, 500, { error: e.message });
    }
  }

  // Serve static files from public/
  let staticPath = urlPath === '/' ? '/index.html' : urlPath;
  const fullPath = path.join(PUBLIC_DIR, staticPath);
  if (fullPath.startsWith(PUBLIC_DIR) && fs.existsSync(fullPath) && fs.statSync(fullPath).isFile()) {
    const ext = path.extname(fullPath);
    res.writeHead(200, { 'Content-Type': MIME_TYPES[ext] || 'application/octet-stream' });
    fs.createReadStream(fullPath).pipe(res);
    return;
  }

  res.writeHead(404, { 'Content-Type': 'text/plain; charset=utf-8' });
  res.end('Not Found');
});

server.listen(PORT, '127.0.0.1', () => {
  console.log(`Visual C IDE rodando em http://127.0.0.1:${PORT}`);
});
