// A working copy of the RazerMac window for the website. Nothing here talks to a real mouse:
// it mirrors the app's screens and reacts to the visitor's own mouse buttons.
(() => {
  const root = document.getElementById('demo');
  if (!root) return;

  const ICON = {
    performance: ['#2f7cf6', '<circle cx="12" cy="13" r="8"/><path d="M12 13l3.5-3.5M12 5V3"/>'],
    lighting: ['#f2455f', '<path d="M9 18h6M10 21h4M12 3a6 6 0 0 0-3.5 10.9c.6.5 1 1.2 1 2.1h5c0-.9.4-1.6 1-2.1A6 6 0 0 0 12 3Z"/>'],
    buttons: ['#7b5cf0', '<rect x="6" y="3" width="12" height="18" rx="6"/><path d="M12 7v3"/>'],
    profiles: ['#3cc8c8', '<rect x="5" y="7" width="14" height="13" rx="2"/><path d="M7 4h10"/>'],
  };
  const TITLE = {
    performance: ['Performance', 'Sensitivity and how often the mouse reports to the Mac.'],
    lighting: ['Lighting', 'Colors and effects. Saved on the mouse, so they stay the same on any computer.'],
    buttons: ['Buttons', 'Choose what each button does. Saved on the mouse.'],
    profiles: ['Profiles', 'Save your settings and switch between them.'],
  };
  const svg = (p, sw = 2.2) => `<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="${sw}" stroke-linecap="round" stroke-linejoin="round">${p}</svg>`;
  const COLORS = ['#ff2a1a', '#ff7a1a', '#ffd23b', '#59f23b', '#5ff0ff', '#1238ff', '#9a2fff', '#ff2e8f', '#ffffff'];
  const EFFECTS = ['Off', 'Static', 'Breathing', 'Spectrum', 'Reactive'];
  const BUTTONS = [['left', 'Left button'], ['right', 'Right button'], ['middle', 'Wheel click'], ['back', 'Back button (rear side)'], ['forward', 'Forward button (front side)'], ['dpi', 'DPI button']];
  const ACTIONS = ['Left click', 'Right click', 'Middle click', 'Back', 'Forward', 'DPI up', 'DPI down', 'Next DPI stage',
    'Copy (⌘C)', 'Paste (⌘V)', 'Undo (⌘Z)', 'Mission Control', 'Play / Pause', 'Volume up', 'Volume down', 'Disabled'];
  const FACTORY = { left: 'Left click', right: 'Right click', middle: 'Middle click', back: 'Back', forward: 'Forward', dpi: 'Next DPI stage' };
  const CLICK = ['Left click', 'Middle click', 'Right click', 'Back', 'Forward'];   // index = MouseEvent.button

  const s = {
    section: 'performance', stages: [400, 800, 1600, 3200, 6400], active: 1, poll: 1000,
    effect: 'Static', color: COLORS[0], brightness: 100, actions: { ...FACTORY }, hover: null, pressed: null,
    profiles: [
      { name: 'Everyday', stages: [400, 800, 1600, 3200, 6400], active: 1, poll: 1000, effect: 'Static', color: COLORS[0], brightness: 100 },
      { name: 'Shooters', stages: [400, 800], active: 0, poll: 1000, effect: 'Reactive', color: COLORS[3], brightness: 100 },
      { name: 'Drawing', stages: [1600], active: 0, poll: 500, effect: 'Breathing', color: COLORS[4], brightness: 60 },
    ],
  };

  root.innerHTML = `
    <div class="app" id="app">
      <aside class="side">
        <div class="drawing" id="draw">
          <div class="glow"></div>
          <img src="/img/demo/none.webp" alt="" draggable="false">
          ${['left', 'right', 'middle', 'back', 'forward'].map(b => `<img class="pressed" data-b="${b}" src="/img/demo/${b}.webp" alt="" draggable="false">`).join('')}
          <div class="ring"></div>
        </div>
        <div class="name">Razer Viper Mini</div>
        <div class="status" id="status"></div>
        <nav>${Object.keys(TITLE).map(k => `<button class="navi" data-s="${k}"><i style="background:${ICON[k][0]}">${svg(ICON[k][1], 2.4)}</i>${TITLE[k][0]}</button>`).join('')}</nav>
        <div class="fw">Firmware 1.3 · Demo</div>
      </aside>
      <main class="content" id="pane"></main>
      <div class="hud" id="hud"></div>
    </div>`;
  const app = root.querySelector('#app'), pane = root.querySelector('#pane'), draw = root.querySelector('#draw');

  // Scale the 820-pixel-wide window to the space it has.
  const fit = () => { app.style.transform = `scale(${root.clientWidth / 820})`; };
  new ResizeObserver(fit).observe(root); fit();

  const dpi = () => s.stages[s.active];
  const header = k => `<div class="head"><i style="background:${ICON[k][0]}">${svg(ICON[k][1], 2)}</i><div><b>${TITLE[k][0]}</b><span>${TITLE[k][1]}</span></div></div>`;
  const toLog = v => Math.log2(v), fromLog = x => Math.max(100, Math.min(8500, Math.round(2 ** x / 50) * 50));

  const views = {
    performance: () => `${header('performance')}
      <div class="label">DPI stages</div>
      <div class="grp">${s.stages.map((v, i) => `
        <div class="row" data-i="${i}">
          <button class="radio ${i === s.active ? 'on' : ''}" data-act="stage" aria-label="Use stage ${i + 1}"></button>
          <input type="range" min="${toLog(100)}" max="${toLog(8500)}" step="0.001" value="${toLog(v)}" data-act="slide" aria-label="Stage ${i + 1} DPI">
          <input class="num" value="${v}" data-act="type" aria-label="Stage ${i + 1} DPI value">
          <button class="minus" data-act="remove" ${s.stages.length === 1 ? 'disabled' : ''} aria-label="Remove stage">−</button>
        </div>`).join('')}
        ${s.stages.length < 5 ? `<div class="row"><button class="pill" data-act="add">+ Add stage</button></div>` : ''}
      </div>
      <p class="foot">The DPI button on the mouse steps through these. Up to 8500 DPI.</p>
      <div class="grp">
        <div class="row"><span class="grow">Polling rate</span><div class="seg">${[125, 500, 1000].map(h => `<button class="${h === s.poll ? 'on' : ''}" data-act="poll" data-v="${h}">${h} Hz</button>`).join('')}</div></div>
        <div class="row"><span class="grow">Pointer speed and acceleration</span><button class="pill">Open Mac settings</button></div>
      </div>`,
    lighting: () => `${header('lighting')}
      <div class="grp">
        <div class="row"><span class="grow">Effect</span><select data-act="effect">${EFFECTS.map(e => `<option ${e === s.effect ? 'selected' : ''}>${e}</option>`).join('')}</select></div>
        ${['Static', 'Breathing', 'Reactive'].includes(s.effect) ? `<div class="row"><span class="grow">Color</span>${COLORS.map(c => `<button class="sw ${c === s.color ? 'on' : ''}" style="background:${c}" data-act="color" data-v="${c}" aria-label="Color ${c}"></button>`).join('')}</div>` : ''}
        ${s.effect !== 'Off' ? `<div class="row"><span class="grow">Brightness</span><input type="range" min="0" max="100" value="${s.brightness}" data-act="bright" style="max-width:220px" aria-label="Brightness"><span class="pct" id="pct">${s.brightness}%</span></div>` : ''}
      </div>
      <p class="foot">${s.effect === 'Reactive' ? 'Lights up each time you click. Try it.' : 'The drawing shows the light as it looks on the mouse.'}</p>`,
    buttons: () => `${header('buttons')}
      <div class="grp">${BUTTONS.map(([b, label]) => `
        <div class="row brow" data-b="${b}"><span class="grow">${label}</span>
          <select data-act="action" data-b="${b}">${ACTIONS.map(a => `<option ${a === s.actions[b] ? 'selected' : ''}>${a}</option>`).join('')}</select></div>`).join('')}
      </div>
      <p class="foot">Point at a row to find the button on the drawing. Press your own mouse buttons to try your choices.</p>
      <div class="grp"><div class="row"><span class="grow">Factory settings</span><button class="pill" data-act="reset">Restore</button></div></div>`,
    profiles: () => `${header('profiles')}
      <div class="grp">${s.profiles.map((p, i) => `
        <div class="row"><span class="grow"><b>${p.name}</b> <span style="color:#999">· ${p.stages.join(' / ')} DPI · ${p.effect}</span></span>
          <button class="pill" data-act="load" data-i="${i}">Apply</button></div>`).join('')}
        <div class="row"><button class="pill" data-act="save">Save current settings</button></div>
      </div>
      <p class="foot">Profiles are also in the menu bar, so you can switch without opening the window.</p>`,
  };

  function render() {
    pane.innerHTML = views[s.section]();
    root.querySelectorAll('.navi').forEach(n => n.classList.toggle('sel', n.dataset.s === s.section));
    paint();
  }
  // Updates only the drawing and status, so sliders keep working while dragged.
  function paint() {
    root.querySelector('#status').textContent = `Connected · ${dpi()} DPI`;
    draw.style.setProperty('--c', s.effect === 'Spectrum' ? '#ff2a1a' : s.color);
    draw.style.setProperty('--b', s.effect === 'Off' ? 0 : s.brightness / 100);
    draw.className = 'drawing ' + s.effect.toLowerCase();
    const lit = s.pressed || (s.section === 'buttons' ? s.hover : null);
    draw.querySelectorAll('.pressed').forEach(i => i.classList.toggle('on', i.dataset.b === lit));
  }

  let hudTimer;
  function hud() {
    const el = root.querySelector('#hud');
    el.innerHTML = `<small>DPI</small><b>${dpi()}</b><div class="dots">${s.stages.map((_, i) => `<i class="${i === s.active ? 'on' : ''}"></i>`).join('')}</div>`;
    el.classList.add('on'); clearTimeout(hudTimer); hudTimer = setTimeout(() => el.classList.remove('on'), 1300);
  }
  function setStage(i) { s.active = (i + s.stages.length) % s.stages.length; hud(); }

  root.addEventListener('click', e => {
    const nav = e.target.closest('.navi');
    if (nav) { s.section = nav.dataset.s; return render(); }
    const t = e.target.closest('[data-act]'); if (!t) return;
    const i = +t.closest('[data-i]')?.dataset.i;
    switch (t.dataset.act) {
      case 'stage': setStage(i); break;
      case 'remove': s.stages.splice(i, 1); s.active = Math.min(s.active, s.stages.length - 1); break;
      case 'add': s.stages.push(Math.min(8500, s.stages[s.stages.length - 1] + 400)); break;
      case 'poll': s.poll = +t.dataset.v; break;
      case 'color': s.color = t.dataset.v; break;
      case 'reset': s.actions = { ...FACTORY }; break;
      case 'load': { const p = s.profiles[t.dataset.i]; Object.assign(s, structuredClone(p)); delete s.name; hud(); break; }
      case 'save': s.profiles.push({ name: `Profile ${s.profiles.length + 1}`, stages: [...s.stages], active: s.active, poll: s.poll, effect: s.effect, color: s.color, brightness: s.brightness }); break;
      default: return;
    }
    render();
  });
  root.addEventListener('input', e => {
    const t = e.target, row = t.closest('[data-i]'), i = row ? +row.dataset.i : -1;
    if (t.dataset.act === 'slide') { s.stages[i] = fromLog(+t.value); row.querySelector('.num').value = s.stages[i]; paint(); }
    if (t.dataset.act === 'bright') { s.brightness = +t.value; root.querySelector('#pct').textContent = s.brightness + '%'; paint(); }
  });
  root.addEventListener('change', e => {
    const t = e.target, i = +t.closest('[data-i]')?.dataset.i;
    if (t.dataset.act === 'type') { const v = parseInt(t.value, 10); if (v) s.stages[i] = Math.max(100, Math.min(8500, v)); render(); }
    if (t.dataset.act === 'effect') { s.effect = t.value; render(); }
    if (t.dataset.act === 'action') { s.actions[t.dataset.b] = t.value; }
  });
  root.addEventListener('keydown', e => { if (e.key === 'Enter' && e.target.dataset.act === 'type') e.target.blur(); });
  root.addEventListener('mouseover', e => { const r = e.target.closest('.brow'); const b = r ? r.dataset.b : null; if (b !== s.hover) { s.hover = b; paint(); } });

  // The visitor's own mouse buttons: light the button on the drawing and do what it's set to in the demo.
  const tryText = document.getElementById('tryText');
  let off;
  function press(n, down) {
    const physical = ['left', 'middle', 'right', 'back', 'forward'][n];
    if (!physical) return;
    if (down) {
      clearTimeout(off); s.pressed = physical; paint();
      if (s.effect === 'Reactive') { draw.classList.add('flash'); requestAnimationFrame(() => requestAnimationFrame(() => draw.classList.remove('flash'))); }
      const a = s.actions[physical];
      if (a === 'DPI up') setStage(Math.min(s.active + 1, s.stages.length - 1));
      else if (a === 'DPI down') setStage(Math.max(s.active - 1, 0));
      else if (a === 'Next DPI stage') setStage(s.active + 1);
      if (a.startsWith('DPI') || a === 'Next DPI stage') paint();
      if (tryText) tryText.innerHTML = `<b>${BUTTONS.find(b => b[0] === physical)[1].replace(/ \(.*/, '')}</b> → ${a}${a === FACTORY[physical] ? '' : ' (remapped)'}`;
    } else if (s.pressed === physical) {
      off = setTimeout(() => { s.pressed = null; paint(); }, 120);
    }
  }
  const inDemo = e => e.target instanceof Element && e.target.closest('.window');
  addEventListener('mousedown', e => { press(e.button, true); if (inDemo(e) && e.button > 2) e.preventDefault(); });
  addEventListener('mouseup', e => { if (inDemo(e) && e.button > 2) e.preventDefault(); press(e.button, false); });
  addEventListener('blur', () => { s.pressed = null; paint(); });
  root.addEventListener('contextmenu', e => e.preventDefault());

  render();
})();
