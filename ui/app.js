/* app.js — Ponte Bidirecional JUCE 8 Native Bridge + Knobs Rotativos Táteis + A/B */

(function () {
  'use strict';

  const GEOM_NAMES = ['Câmara', 'Fita', 'Membrana', 'Espiral'];
  const MAT_NAMES = ['Madeira Quente', 'Vidro Oco', 'Bronze Ressonante', 'Pedra Escura', 'Âmbar Suave'];

  // JUCE 8 Native Function caller (falls back gracefully if previewed in a regular browser)
  let nextPromiseId = 1;
  const pendingPromises = new Map();

  function hasJuceBackend() {
    return Boolean(window.__JUCE__ && window.__JUCE__.backend);
  }

  if (hasJuceBackend()) {
    window.__JUCE__.backend.addEventListener('__juce__complete', (ev) => {
      const p = pendingPromises.get(ev.promiseId);
      if (p) {
        pendingPromises.delete(ev.promiseId);
        p.resolve(ev.result);
      }
    });
  }

  function callNative(name, ...params) {
    if (!hasJuceBackend()) return Promise.resolve(null);
    const promiseId = nextPromiseId++;
    return new Promise((resolve) => {
      pendingPromises.set(promiseId, { resolve });
      window.__JUCE__.backend.emitEvent('__juce__invoke', { name, params, resultId: promiseId });
    });
  }

  // Local reactive state
  const state = {
    geometry: 0, material: 0, blendGeometry: 0, morph: 0, abstraction: 0.1,
    dimX: 1.2, dimY: 0.8, dimZ: 0.5, damping: 0.4, brightness: 0.65,
    resonance: 1.05, durationSec: 1.8, wetMix: 0.68, bodyGain: 0.85,
    fdnGain: 0.45, exciteGain: 1.0, bowAmount: 0, freeze: 0, pitchLock: 0,
    rootPitchClass: 0, scaleIndex: 0, bypass: 0, outputTrimDb: 0,
    loopOn: false, presetIndex: 0
  };

  let activeSlot = 'A';
  const abSlots = { A: null, B: null };

  const elStatus = document.getElementById('status-pill');
  const elCaption = document.getElementById('canvas-caption');
  const elVuIn = document.getElementById('vu-in');
  const elVuOut = document.getElementById('vu-out');
  const selPreset = document.getElementById('sel-preset');
  const selBlend = document.getElementById('sel-blend');
  const selScale = document.getElementById('sel-scale');
  const selRoot = document.getElementById('sel-root');
  const btnFreeze = document.getElementById('btn-freeze');
  const btnBypass = document.getElementById('btn-bypass');
  const btnPaper = document.getElementById('btn-paper');
  const btnExport = document.getElementById('btn-export');
  const btnTransmute = document.getElementById('btn-transmute');
  const btnPluck = document.getElementById('btn-pluck');
  const btnImpulse = document.getElementById('btn-impulse');
  const btnBreath = document.getElementById('btn-breath');
  const btnLoop = document.getElementById('btn-loop');
  const btnPitchLock = document.getElementById('btn-pitchlock');
  const btnView = document.getElementById('btn-view');
  const btnAb = document.getElementById('btn-ab');

  function setStatus(msg) {
    if (elStatus) elStatus.textContent = msg;
  }

  function updateCaption() {
    const g = GEOM_NAMES[Math.round(state.geometry)] || 'Câmara';
    const m = MAT_NAMES[Math.round(state.material)] || 'Madeira Quente';
    const dims = `${state.dimX.toFixed(1)} × ${state.dimY.toFixed(1)} × ${state.dimZ.toFixed(1)} m`;
    const morphTxt = state.blendGeometry > 0 && state.morph > 0.02
      ? ` · Quimera ${Math.round(state.morph * 100)}%` : '';
    elCaption.textContent = `${g} · ${m} · ${dims}${morphTxt}`;
  }

  function setParam(id, value, sendToNative = true) {
    state[id] = value;
    canvasView.updateState(state);
    updateCaption();
    updateKnobVisual(id);
    if (sendToNative) callNative('setParam', id, Number(value));
  }

  // Instantiate Painterly 3D Canvas
  const canvasView = new window.SayrBodyPainterlyCanvas(document.getElementById('body-canvas'), {
    onStrike: () => {
      callNative('triggerExciter', 0);
      setStatus('Pulso acústico enviado à câmara');
    },
    onSculpt: (dx, dy) => {
      const nx = Math.max(0.2, Math.min(4.0, Number((state.dimX + dx).toFixed(2))));
      const ny = Math.max(0.2, Math.min(4.0, Number((state.dimY + dy).toFixed(2))));
      setParam('dimX', nx, true);
      setParam('dimY', ny, true);
    },
    onSculptZ: (dz) => {
      const nz = Math.max(0.2, Math.min(4.0, Number((state.dimZ + dz).toFixed(2))));
      setParam('dimZ', nz, true);
    }
  });

  // Formatters for knobs
  function formatVal(val, unit) {
    if (unit === '%') return `${Math.round(val * 100)}%`;
    if (unit === 'm') return `${val.toFixed(1)}m`;
    if (unit === 's') return `${val.toFixed(1)}s`;
    if (unit === 'dB') return `${val >= 0 ? '+' : ''}${val.toFixed(1)} dB`;
    return val.toFixed(2);
  }

  // Build custom SVG rotary knobs
  const knobControllers = new Map();

  function polarToCartesian(cx, cy, r, angleDeg) {
    const rad = ((angleDeg - 90) * Math.PI) / 180.0;
    return { x: cx + r * Math.cos(rad), y: cy + r * Math.sin(rad) };
  }

  function describeArc(cx, cy, r, startAngle, endAngle) {
    const start = polarToCartesian(cx, cy, r, endAngle);
    const end = polarToCartesian(cx, cy, r, startAngle);
    const largeArc = endAngle - startAngle <= 180 ? '0' : '1';
    return `M ${start.x} ${start.y} A ${r} ${r} 0 ${largeArc} 0 ${end.x} ${end.y}`;
  }

  function buildKnobs() {
    document.querySelectorAll('.knob-slot').forEach((slot) => {
      const paramId = slot.dataset.param;
      const label = slot.dataset.label;
      const min = Number(slot.dataset.min);
      const max = Number(slot.dataset.max);
      const def = Number(slot.dataset.default);
      const unit = slot.dataset.unit || '';

      // 11 marcas radiais gravadas (-135° a +135°)
      let ticksSvg = '';
      for (let t = 0; t <= 10; t++) {
        const ang = -135 + t * 27;
        const p1 = polarToCartesian(32, 32, t % 5 === 0 ? 27.2 : 28.1, ang);
        const p2 = polarToCartesian(32, 32, 30.8, ang);
        ticksSvg += `<line x1="${p1.x.toFixed(1)}" y1="${p1.y.toFixed(1)}" x2="${p2.x.toFixed(1)}" y2="${p2.y.toFixed(1)}" stroke="var(--knob-tick)" stroke-width="${t % 5 === 0 ? 1.3 : 0.85}" stroke-linecap="round" />`;
      }

      // Ícone estranho/esotérico exclusivo por parâmetro (desenho matte vivo que gira, respira e muta)
      const GLYPHS = {
        morph: `
          <g class="k-glyph">
            <circle class="g-a" cx="28.5" cy="32" r="7.5" fill="none" stroke="var(--accent)" stroke-width="1.25" />
            <circle class="g-b" cx="35.5" cy="32" r="7.5" fill="none" stroke="var(--accent-2)" stroke-width="1.25" stroke-dasharray="2.2 1.8" />
            <circle cx="32" cy="32" r="2.0" fill="var(--text)" />
          </g>`,
        abstraction: `
          <g class="k-glyph">
            <path d="M21 32 Q32 23 43 32 Q32 41 21 32 Z" fill="none" stroke="var(--accent)" stroke-width="1.25" />
            <circle class="g-pupil" cx="32" cy="32" r="3.4" fill="none" stroke="var(--text)" stroke-width="1.2" />
            <circle cx="32" cy="32" r="1.4" fill="var(--accent)" />
            <path d="M32 20 L32 23 M32 41 L32 44 M23 24 L25 26 M41 24 L39 26 M23 40 L25 38 M41 40 L39 38" stroke="var(--accent-2)" stroke-width="1.0" stroke-linecap="round" />
          </g>`,
        dimX: `
          <g class="k-glyph">
            <polygon points="21,32 26,27 26,37" fill="none" stroke="var(--accent)" stroke-width="1.15" />
            <polygon points="43,32 38,27 38,37" fill="none" stroke="var(--accent)" stroke-width="1.15" />
            <line x1="26" y1="32" x2="38" y2="32" stroke="var(--text)" stroke-width="1.25" />
            <circle cx="32" cy="32" r="2.1" fill="var(--accent-2)" />
          </g>`,
        dimY: `
          <g class="k-glyph">
            <polygon points="32,21 27,26 37,26" fill="none" stroke="var(--accent)" stroke-width="1.15" />
            <polygon points="32,43 27,38 37,38" fill="none" stroke="var(--accent)" stroke-width="1.15" />
            <line x1="32" y1="26" x2="32" y2="38" stroke="var(--text)" stroke-width="1.25" />
            <circle cx="32" cy="32" r="2.1" fill="var(--accent-2)" />
          </g>`,
        dimZ: `
          <g class="k-glyph">
            <polygon points="32,22 41,28 32,34 23,28" fill="none" stroke="var(--accent)" stroke-width="1.2" />
            <polygon points="32,29 39,34 32,41 25,34" fill="none" stroke="var(--accent-2)" stroke-width="1.15" stroke-dasharray="2 1.5" />
          </g>`,
        bowAmount: `
          <g class="k-glyph">
            <path d="M22 36 Q32 22 42 36" fill="none" stroke="var(--accent)" stroke-width="1.3" stroke-linecap="round" />
            <path d="M23 33 Q27.5 29 32 33 T41 33" fill="none" stroke="var(--text)" stroke-width="1.1" />
            <circle cx="32" cy="26.5" r="1.5" fill="var(--accent-2)" />
          </g>`,
        exciteGain: `
          <g class="k-glyph">
            <path d="M32 21 L34 29 L42 32 L34 35 L32 43 L30 35 L22 32 L30 29 Z" fill="none" stroke="var(--accent)" stroke-width="1.2" stroke-linejoin="round" />
            <circle cx="32" cy="32" r="2.1" fill="var(--text)" />
          </g>`,
        wetMix: `
          <g class="k-glyph">
            <circle cx="32" cy="32" r="9.5" fill="none" stroke="var(--accent)" stroke-width="1.25" />
            <path d="M32 22.5 A9.5 9.5 0 0 1 32 41.5 A6.2 9.5 0 0 0 32 22.5 Z" fill="var(--accent)" fill-opacity="0.34" stroke="var(--text)" stroke-width="1.0" />
          </g>`,
        durationSec: `
          <g class="k-glyph">
            <path d="M32 32 C32 29.5 35 29.5 35.5 32 C36 35.5 30 37 28 33.5 C25.5 29 30.5 24 36 26 C41 28 41.5 36 36 39.5 C30 42.5 23.5 38 23.5 32" fill="none" stroke="var(--accent)" stroke-width="1.25" stroke-linecap="round" />
            <circle cx="32" cy="32" r="1.6" fill="var(--text)" />
          </g>`,
        resonance: `
          <g class="k-glyph">
            <ellipse cx="32" cy="32" rx="10" ry="4.5" fill="none" stroke="var(--accent)" stroke-width="1.15" />
            <ellipse cx="32" cy="32" rx="10" ry="4.5" transform="rotate(60 32 32)" fill="none" stroke="var(--accent-2)" stroke-width="1.15" />
            <ellipse cx="32" cy="32" rx="10" ry="4.5" transform="rotate(120 32 32)" fill="none" stroke="var(--text)" stroke-opacity="0.7" stroke-width="1.0" />
            <circle cx="32" cy="32" r="2.0" fill="var(--accent)" />
          </g>`,
        damping: `
          <g class="k-glyph">
            <polygon points="32,22 40.5,27 40.5,37 32,42 23.5,37 23.5,27" fill="none" stroke="var(--accent-2)" stroke-width="1.2" />
            <polygon points="32,26 37,29 37,35 32,38 27,35 27,29" fill="none" stroke="var(--accent)" stroke-width="1.15" />
            <circle cx="32" cy="32" r="1.6" fill="var(--text)" />
          </g>`,
        brightness: `
          <g class="k-glyph">
            <circle cx="32" cy="32" r="4.8" fill="none" stroke="var(--accent)" stroke-width="1.25" />
            <path d="M32 20.5 V24.5 M32 39.5 V43.5 M20.5 32 H24.5 M39.5 32 H43.5 M24 24 L26.8 26.8 M37.2 37.2 L40 40 M40 24 L37.2 26.8 M26.8 37.2 L24 40" stroke="var(--text)" stroke-width="1.15" stroke-linecap="round" />
          </g>`,
        outputTrimDb: `
          <g class="k-glyph">
            <path d="M24 35 Q32 23 40 35" fill="none" stroke="var(--accent-2)" stroke-width="1.2" />
            <line x1="32" y1="22" x2="32" y2="41" stroke="var(--accent)" stroke-width="1.25" stroke-linecap="round" />
            <circle cx="32" cy="32" r="2.2" fill="var(--text)" />
          </g>`,
        bodyGain: `
          <g class="k-glyph">
            <path d="M32 21.5 C37.5 23 40 28.5 38.5 35 C37 40 34.5 42 32 42 C29.5 42 27 40 25.5 35 C24 28.5 26.5 23 32 21.5 Z" fill="none" stroke="var(--accent)" stroke-width="1.25" />
            <circle cx="32" cy="31" r="2.6" fill="none" stroke="var(--text)" stroke-width="1.1" />
          </g>`,
        fdnGain: `
          <g class="k-glyph">
            <polygon points="32,21 43,32 32,43 21,32" fill="none" stroke="var(--accent)" stroke-width="1.2" />
            <polygon points="32,25.5 38.5,32 32,38.5 25.5,32" fill="none" stroke="var(--accent-2)" stroke-width="1.1" />
            <circle cx="32" cy="32" r="1.5" fill="var(--text)" />
          </g>`
      };

      const glyphSvg = GLYPHS[paramId] || GLYPHS.resonance;

      const wrap = document.createElement('div');
      wrap.className = 'knob-widget';
      wrap.innerHTML = `
        <svg viewBox="0 0 64 64">
          ${ticksSvg}
          <path class="k-track" d="${describeArc(32, 32, 23.5, -135, 135)}" fill="none" stroke="var(--knob-track)" stroke-width="3.0" stroke-linecap="round" />
          <path class="k-arc" d="" fill="none" stroke="var(--accent)" stroke-width="3.2" stroke-linecap="round" />
          <circle cx="32" cy="32" r="18.2" fill="var(--knob-face)" stroke="var(--knob-ring)" stroke-width="1.15" />
          <g class="k-glyph-rot" transform="rotate(0 32 32)">
            ${glyphSvg}
          </g>
          <circle class="k-dot" cx="32" cy="15.5" r="2.2" fill="var(--accent)" />
        </svg>
        <span class="knob-value"></span>
        <span class="knob-label">${label}</span>
      `;
      slot.appendChild(wrap);

      const arcEl = wrap.querySelector('.k-arc');
      const glyphRotEl = wrap.querySelector('.k-glyph-rot');
      const dotEl = wrap.querySelector('.k-dot');
      const valEl = wrap.querySelector('.knob-value');

      const render = (v) => {
        const clamped = Math.max(min, Math.min(max, Number(v)));
        const norm = (clamped - min) / (max - min);
        const angle = -135 + norm * 270;
        if (norm > 0.005) {
          arcEl.setAttribute('d', describeArc(32, 32, 23.5, -135, angle));
        } else {
          arcEl.setAttribute('d', '');
        }
        const scaleGlyph = 0.86 + norm * 0.28;
        glyphRotEl.setAttribute('transform', `translate(32 32) rotate(${angle.toFixed(1)}) scale(${scaleGlyph.toFixed(3)}) translate(-32 -32)`);
        const dotPos = polarToCartesian(32, 32, 18.2, angle);
        dotEl.setAttribute('cx', dotPos.x.toFixed(1));
        dotEl.setAttribute('cy', dotPos.y.toFixed(1));
        valEl.textContent = formatVal(clamped, unit);
      };

      let dragging = false;
      let startY = 0;
      let startVal = def;

      wrap.addEventListener('pointerdown', (ev) => {
        dragging = true;
        startY = ev.clientY;
        startVal = state[paramId] ?? def;
        wrap.setPointerCapture(ev.pointerId);
      });

      wrap.addEventListener('pointermove', (ev) => {
        if (!dragging) return;
        const scale = ev.shiftKey ? 420 : 150;
        const delta = (startY - ev.clientY) / scale;
        const next = Math.max(min, Math.min(max, startVal + delta * (max - min)));
        setParam(paramId, next, true);
      });

      const stopDrag = () => { dragging = false; };
      wrap.addEventListener('pointerup', stopDrag);
      wrap.addEventListener('pointercancel', stopDrag);

      wrap.addEventListener('dblclick', () => {
        setParam(paramId, def, true);
      });

      wrap.addEventListener('wheel', (ev) => {
        ev.preventDefault();
        const step = (max - min) * (ev.shiftKey ? 0.008 : 0.025);
        const next = Math.max(min, Math.min(max, (state[paramId] ?? def) + (ev.deltaY < 0 ? step : -step)));
        setParam(paramId, next, true);
      }, { passive: false });

      knobControllers.set(paramId, render);
      render(state[paramId] ?? def);
    });
  }

  function updateKnobVisual(paramId) {
    const fn = knobControllers.get(paramId);
    if (fn) fn(state[paramId]);
  }

  function syncAllUI() {
    document.querySelectorAll('#geom-group .chip').forEach((b) => {
      b.classList.toggle('is-active', Number(b.dataset.geom) === Math.round(state.geometry));
    });
    document.querySelectorAll('#mat-group .chip').forEach((b) => {
      b.classList.toggle('is-active', Number(b.dataset.mat) === Math.round(state.material));
    });
    selBlend.value = String(Math.round(state.blendGeometry || 0));
    selScale.value = String(Math.round(state.scaleIndex || 0));
    selRoot.value = String(Math.round(state.rootPitchClass || 0));
    btnFreeze.classList.toggle('is-active', Boolean(state.freeze >= 0.5));
    btnBypass.classList.toggle('is-active', Boolean(state.bypass >= 0.5));
    btnLoop.classList.toggle('is-active', Boolean(state.loopOn));
    const pl = Boolean(state.pitchLock >= 0.5);
    btnPitchLock.classList.toggle('is-active', pl);
    btnPitchLock.textContent = pl ? 'Ativo' : 'Desligado';

    knobControllers.forEach((fn, id) => fn(state[id]));
    canvasView.updateState(state);
    updateCaption();
  }

  function auditionIfIdle(notice) {
    if (state.bypass < 0.5 && !state.loopOn && (state.bowAmount || 0) < 0.05) {
      canvasView.triggerRipple();
      callNative('triggerExciter', 0);
    }
    if (notice) setStatus(notice);
  }

  // Wire controls
  document.querySelectorAll('#geom-group .chip').forEach((btn) => {
    btn.addEventListener('click', () => {
      const idx = Number(btn.dataset.geom);
      setParam('geometry', idx, true);
      syncAllUI();
      auditionIfIdle(`Forma: ${GEOM_NAMES[idx] || ''}`);
    });
  });

  document.querySelectorAll('#mat-group .chip').forEach((btn) => {
    btn.addEventListener('click', () => {
      const idx = Number(btn.dataset.mat);
      setParam('material', idx, true);
      syncAllUI();
      auditionIfIdle(`Material: ${MAT_NAMES[idx] || ''}`);
    });
  });

  selBlend.addEventListener('change', () => {
    const v = Number(selBlend.value);
    setParam('blendGeometry', v, true);
    if (v > 0 && state.morph < 0.05) setParam('morph', 0.5, true);
    syncAllUI();
    auditionIfIdle(v > 0 ? 'Fusão Quimérica ativada' : 'Forma pura restaurada');
  });

  selScale.addEventListener('change', () => {
    setParam('scaleIndex', Number(selScale.value), true);
    if (state.pitchLock < 0.5) setParam('pitchLock', 1, true);
    syncAllUI();
    auditionIfIdle(`Escala afinada: ${selScale.options[selScale.selectedIndex]?.text || ''}`);
  });

  selRoot.addEventListener('change', () => {
    setParam('rootPitchClass', Number(selRoot.value), true);
    if (state.pitchLock < 0.5) setParam('pitchLock', 1, true);
    syncAllUI();
    auditionIfIdle(`Tônica: ${selRoot.options[selRoot.selectedIndex]?.text || ''}`);
  });

  btnPitchLock.addEventListener('click', () => {
    const next = state.pitchLock >= 0.5 ? 0 : 1;
    setParam('pitchLock', next, true);
    syncAllUI();
    auditionIfIdle(next ? 'Afinação na escala ativada' : 'Modos livres da geometria');
  });

  btnFreeze.addEventListener('click', () => {
    const next = state.freeze >= 0.5 ? 0 : 1;
    setParam('freeze', next, true);
    syncAllUI();
    setStatus(next ? 'Ressonância congelada' : 'Congelamento liberado');
  });

  btnBypass.addEventListener('click', () => {
    const next = state.bypass >= 0.5 ? 0 : 1;
    setParam('bypass', next, true);
    syncAllUI();
    setStatus(next ? 'Bypass ativo (som seco)' : 'Ressonador ativo');
  });

  btnPaper.addEventListener('click', () => {
    const cur = document.documentElement.getAttribute('data-paper');
    const next = cur === 'light' ? 'dark' : 'light';
    document.documentElement.setAttribute('data-paper', next);
    btnPaper.textContent = next === 'light' ? 'Papel Escuro' : 'Papel Claro';
  });

  btnPluck.addEventListener('click', () => {
    canvasView.triggerRipple();
    callNative('triggerExciter', 0);
    setStatus('Pulso dedilhado');
  });

  btnImpulse.addEventListener('click', () => {
    canvasView.triggerRipple();
    callNative('triggerExciter', 1);
    setStatus('Impulso acústico');
  });

  btnBreath.addEventListener('click', () => {
    canvasView.triggerRipple();
    callNative('triggerExciter', 2);
    setStatus('Sopro contínuo');
  });

  btnLoop.addEventListener('click', () => {
    state.loopOn = !state.loopOn;
    callNative('setLoop', state.loopOn);
    syncAllUI();
    setStatus(state.loopOn ? 'Loop de excitação ativo' : 'Loop pausado');
  });

  btnTransmute.addEventListener('click', async () => {
    canvasView.triggerRipple();
    const res = await callNative('transmute');
    if (res && typeof res === 'object') {
      Object.assign(state, res);
      syncAllUI();
    }
    setStatus('Nova forma acústica esculpida');
  });

  btnExport.addEventListener('click', async () => {
    const msg = await callNative('exportIR');
    if (msg) setStatus(String(msg));
  });

  selPreset.addEventListener('change', async () => {
    const idx = Number(selPreset.value);
    canvasView.triggerRipple();
    const res = await callNative('applyPreset', idx);
    if (res && typeof res === 'object') {
      Object.assign(state, res);
      syncAllUI();
      setStatus(`Preset: ${selPreset.options[selPreset.selectedIndex]?.text || ''}`);
    }
  });

  btnView.addEventListener('click', () => {
    const m = canvasView.cycleViewMode();
    const labels = { watercolor: 'Vista: Aquarela', modes: 'Vista: 16 Modos', envelope: 'Vista: Decaimento' };
    btnView.textContent = labels[m] || 'Vista: Aquarela';
  });

  btnAb.addEventListener('click', () => {
    abSlots[activeSlot] = { ...state };
    activeSlot = activeSlot === 'A' ? 'B' : 'A';
    btnAb.textContent = `Slot ${activeSlot}`;
    if (abSlots[activeSlot]) {
      Object.assign(state, abSlots[activeSlot]);
      Object.keys(state).forEach((k) => {
        if (typeof state[k] === 'number' && k !== 'presetIndex') callNative('setParam', k, state[k]);
      });
      syncAllUI();
    }
  });

  // Keyboard shortcut: Space triggers acoustic pulse
  window.addEventListener('keydown', (ev) => {
    if (ev.code === 'Space' && !['INPUT', 'SELECT', 'BUTTON'].includes(document.activeElement?.tagName)) {
      ev.preventDefault();
      canvasView.triggerRipple();
      callNative('triggerExciter', 0);
    }
  });

  // Listen to 30fps native C++20 telemetry & notices
  if (hasJuceBackend()) {
    window.__JUCE__.backend.addEventListener('sayrTelemetry', (tel) => {
      if (!tel) return;
      if (elVuIn) elVuIn.style.width = `${Math.min(100, Math.round((tel.inPeak || 0) * 140))}%`;
      if (elVuOut) elVuOut.style.width = `${Math.min(100, Math.round((tel.outPeak || 0) * 140))}%`;
      canvasView.updateTelemetry(tel.outPeak || 0, tel.modes || []);
    });

    window.__JUCE__.backend.addEventListener('sayrNotice', (msg) => {
      if (msg) setStatus(String(msg));
    });
  }

  // Bootstrap
  buildKnobs();
  callNative('getState').then((initial) => {
    if (initial && typeof initial === 'object') {
      if (Array.isArray(initial.presets)) {
        selPreset.innerHTML = '';
        initial.presets.forEach((name, idx) => {
          const opt = document.createElement('option');
          opt.value = String(idx);
          opt.textContent = name;
          selPreset.appendChild(opt);
        });
      }
      Object.assign(state, initial);
      selPreset.value = String(state.presetIndex || 0);
      syncAllUI();
    } else {
      syncAllUI();
    }
  });
})();
