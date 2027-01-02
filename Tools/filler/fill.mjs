// Opens an application in its own Chrome window and fills it in. It never presses Submit: you do.
// Usage: node fill.mjs request.json   (needs Node 22 or later and Google Chrome; no packages)
import { spawn, execFileSync } from 'node:child_process';
import { existsSync, readFileSync, writeFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import path from 'node:path';

const request = JSON.parse(readFileSync(process.argv[2], 'utf8'));
const chrome = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
const sleep = ms => new Promise(done => setTimeout(done, ms));
const finish = result => { writeFileSync(request.result, JSON.stringify(result)); process.exit(0); };

const escape = text => text.replace(/&/g, '&amp;').replace(/</g, '&lt;');

function resumePdf() {
  const page = path.join(request.workDir, 'resume_upload.html');
  const pdf = path.join(request.workDir, `${request.name.replace(/[^\w ]/g, '')} Resume.pdf`);
  writeFileSync(page, `<meta charset="utf-8"><style>@page{margin:0.6in}body{font:10.5pt/1.35 Helvetica,Arial;white-space:pre-wrap}</style>${escape(request.resume)}`);
  execFileSync(chrome, ['--headless=new', '--no-pdf-header-footer', `--user-data-dir=${path.join(request.workDir, 'pdf-browser')}`,
    `--print-to-pdf=${pdf}`, pathToFileURL(page).href], { stdio: 'ignore', timeout: 60000 });
  return pdf;
}

// A window of its own, kept between applications, so it never touches your everyday Chrome.
async function browser() {
  const profile = path.join(request.workDir, 'browser');
  const portFile = path.join(profile, 'DevToolsActivePort');
  const connect = async () => {
    const [port, endpoint] = readFileSync(portFile, 'utf8').split('\n');
    const socket = new WebSocket(`ws://127.0.0.1:${port}${endpoint}`);
    await new Promise((ok, fail) => { socket.onopen = ok; socket.onerror = fail; });
    return socket;
  };
  if (existsSync(portFile)) {
    try { return await connect(); } catch { /* the window was closed; start another */ }
  }
  spawn(chrome, [`--user-data-dir=${profile}`, '--remote-debugging-port=0', '--no-first-run',
    '--no-default-browser-check',
    ...(process.env.FILL_HEADLESS ? ['--headless=new'] : []), 'about:blank'], { detached: true, stdio: 'ignore' }).unref();
  for (let i = 0; i < 60; i++) {
    await sleep(500);
    try { return await connect(); } catch { /* not up yet */ }
  }
  throw new Error('Chrome did not start');
}

// Runs inside the page. Fills text fields and hands back the resume's file input.
const fillPage = data => {
  const filled = [], left = [];
  const put = (field, value, label) => {
    if (!field || !value) { left.push(label); return; }
    const proto = field.tagName === 'TEXTAREA' ? HTMLTextAreaElement.prototype : HTMLInputElement.prototype;
    Object.getOwnPropertyDescriptor(proto, 'value').set.call(field, value);
    field.dispatchEvent(new Event('input', { bubbles: true }));
    field.dispatchEvent(new Event('change', { bubbles: true }));
    filled.push(label);
  };
  const byLabel = text => {
    const wanted = text.trim().toLowerCase();
    const label = [...document.querySelectorAll('label')].find(l => l.textContent.trim().toLowerCase().startsWith(wanted));
    return label && (label.control || document.getElementById(label.htmlFor));
  };
  const [first, ...rest] = data.name.split(' ');
  put(document.querySelector('#first_name') || byLabel('First Name'), first, 'first name');
  put(document.querySelector('#last_name') || byLabel('Last Name'), rest.join(' '), 'last name');
  put(document.querySelector('#email') || byLabel('Email'), data.email, 'email');
  put(document.querySelector('#phone') || byLabel('Phone'), data.phone, 'phone');
  for (const { question, answer } of data.answers) {
    put(byLabel(question), answer, question.slice(0, 60));
  }
  return { filled, left };
};

try {
  const socket = await browser();
  let next = 0;
  const waiting = new Map();
  socket.onmessage = event => {
    const message = JSON.parse(event.data);
    waiting.get(message.id)?.(message);
    waiting.delete(message.id);
  };
  const send = (method, params = {}, sessionId) => new Promise((ok, fail) => {
    const id = ++next;
    waiting.set(id, m => m.error ? fail(new Error(m.error.message)) : ok(m.result));
    socket.send(JSON.stringify({ id, method, params, sessionId }));
  });

  const { targetId } = await send('Target.createTarget', { url: request.url });
  const { sessionId } = await send('Target.attachToTarget', { targetId, flatten: true });
  const run = (expression, byValue = true) =>
    send('Runtime.evaluate', { expression, returnByValue: byValue }, sessionId);

  let ready = false;
  for (let i = 0; i < 40 && !ready; i++) {
    await sleep(500);
    ready = (await run(`!!document.querySelector('#first_name, input[type=file]')`)).result.value;
  }
  if (!ready) finish({ ok: false, note: 'I opened the page but found no form. Fill it by hand.' });
  await sleep(1000);

  const { filled, left } = (await run(`(${fillPage})(${JSON.stringify(request)})`)).result.value;
  const input = (await run(`document.querySelector('#resume') || document.querySelector('input[type=file]')`, false)).result;
  if (input.objectId) {
    await send('DOM.setFileInputFiles', { files: [resumePdf()], objectId: input.objectId }, sessionId);
    filled.push('resume');
  } else {
    left.push('resume');
  }
  await send('Target.activateTarget', { targetId });
  finish({ ok: true, note: `Filled ${filled.join(', ') || 'nothing'}.`
    + (left.length ? ` Do these yourself: ${left.join(', ')}.` : '') + ' Check every field, then press Submit.' });
} catch (error) {
  finish({ ok: false, note: `Could not fill the form: ${error.message}` });
}
