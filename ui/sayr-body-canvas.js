/* sayr-body-canvas.js (v4.0) — Escultura Paramétrica 3D Dinâmica (Estética Matte / Tinta & Papel)
 * - Retorno ao núcleo 3D paramétrico altamente mutável (Exo-casca + Endo-núcleo contra-rotativo)
 * - 4 topologias 3D radicais e contínuas com Fusão Quimérica vértice-a-vértice (Forma A <-> Forma B)
 * - Sensível a TODOS os parâmetros: dimX/Y/Z, Quimera, Anomalia, Material, Amortecimento, Brilho,
 *   Ressonância, Congelar e os 16 modos acústicos ao vivo vindos do DSP C++20
 * - Estética 100% matte / papel de arquivo / nanquim e pigmento orgânico (ZERO brilho metálico ou neon)
 */

(function () {
  'use strict';

  const GEOM_KEYS = ['chamber', 'ribbon', 'membrane', 'spiral'];

  // Paletas matte de pigmento natural por Material (sem brilhos especulares/metálicos)
  const MAT_PALETTES_DARK = [
    { name: 'Madeira Quente',  ink: '#e5d8c5', primary: '#c88d55', secondary: '#8f5b34', fill: 'rgba(182, 118, 66, 0.14)',  core: 'rgba(218, 158, 100, 0.24)' },
    { name: 'Vidro Oco',       ink: '#dfeae8', primary: '#8eb8b4', secondary: '#5e878c', fill: 'rgba(132, 178, 174, 0.13)', core: 'rgba(176, 212, 208, 0.22)' },
    { name: 'Bronze Opaco',    ink: '#e6decb', primary: '#b89f6d', secondary: '#6b8072', fill: 'rgba(168, 144, 96, 0.14)',  core: 'rgba(196, 172, 120, 0.22)' },
    { name: 'Pedra Escura',    ink: '#dcd6ce', primary: '#96928c', secondary: '#5c5955', fill: 'rgba(128, 124, 118, 0.16)', core: 'rgba(168, 162, 154, 0.20)' },
    { name: 'Âmbar Suave',     ink: '#ecdcc6', primary: '#cf8e4e', secondary: '#9e5c3b', fill: 'rgba(198, 128, 68, 0.14)',  core: 'rgba(224, 160, 96, 0.22)' }
  ];

  const MAT_PALETTES_LIGHT = [
    { name: 'Madeira Quente',  ink: '#2b221a', primary: '#8c4f26', secondary: '#593318', fill: 'rgba(140, 79, 38, 0.11)',  core: 'rgba(140, 79, 38, 0.18)' },
    { name: 'Vidro Oco',       ink: '#1d2929', primary: '#396b68', secondary: '#24474a', fill: 'rgba(57, 107, 104, 0.10)', core: 'rgba(57, 107, 104, 0.16)' },
    { name: 'Bronze Opaco',    ink: '#282319', primary: '#7a6335', secondary: '#3e5447', fill: 'rgba(122, 99, 53, 0.11)',  core: 'rgba(122, 99, 53, 0.17)' },
    { name: 'Pedra Escura',    ink: '#1f1e1c', primary: '#4c4945', secondary: '#2d2b29', fill: 'rgba(76, 73, 69, 0.12)',   core: 'rgba(76, 73, 69, 0.18)' },
    { name: 'Âmbar Suave',     ink: '#2c2015', primary: '#9b5420', secondary: '#6b3519', fill: 'rgba(155, 84, 32, 0.11)',  core: 'rgba(155, 84, 32, 0.18)' }
  ];

  function isLightPaper() {
    return document.documentElement.getAttribute('data-paper') === 'light';
  }

  // Superfícies paramétricas 3D com grande capacidade de mutação
  function sampleSurface3D(geomIdx, u, v, t, sx, sy, sz, absAmt, dampAmt, modalRipple) {
    const breathe = 1 + (0.045 + modalRipple * 0.12) * Math.sin(t * 1.25 + u * 2 + v);
    const fold = 1.0 - dampAmt * 0.35;

    if (geomIdx === 1) {
      // 1: Fita (Lâmina de Möbius / Fita Hiperbólica Retorcida)
      const a = u - Math.PI;
      const b = (v / Math.PI) - 1.0; // [-1, 1]
      const twist = 0.5 + absAmt * 1.65;
      const wBand = 0.32 + absAmt * 0.24;
      const r = 0.82 + wBand * b * Math.cos(a * twist + t * 0.38);
      const x = sx * r * Math.cos(a) * 1.08 * breathe;
      const z = sz * r * Math.sin(a) * 1.08 * breathe;
      const y = sy * (wBand * 1.45 * b * Math.sin(a * twist + t * 0.38) +
                      0.26 * Math.cos(3 * a - v + t * 0.6) * (0.28 + absAmt) * fold);
      return [x, y, z];
    }

    if (geomIdx === 2) {
      // 2: Membrana (Domo de Bessel / Medusa Acústica com Dobras Radiais)
      const radial = v / (Math.PI * 2); // 0..1
      const rimWave = 1 + (0.16 + absAmt * 0.38) * Math.cos((4 + Math.round(absAmt * 4)) * u + t * 0.85) * radial;
      const r = (0.16 + 0.88 * Math.sin(radial * Math.PI * 0.85)) * rimWave;
      const x = sx * r * Math.cos(u) * breathe;
      const z = sz * r * Math.sin(u) * breathe;
      const dome = Math.cos(radial * Math.PI * 0.92) * 0.78;
      const bessel = Math.sin(radial * (7.0 + absAmt * 6.0) - t * 1.35) * (0.14 + absAmt * 0.24 + modalRipple * 0.18) * fold;
      const y = sy * (dome + bessel);
      return [x, y, z];
    }

    if (geomIdx === 3) {
      // 3: Espiral (Nó Toroidal / Conduto de Klein Não-Euclidiano)
      const p = 2;
      const q = 3 + Math.round(absAmt * 2);
      const core = 0.66 + (0.26 + absAmt * 0.14) * Math.cos(q * u + t * 0.34);
      const tubeR = 0.22 + 0.09 * Math.sin(4 * u - t * 0.9) + absAmt * 0.16 * Math.cos(5 * v);
      const x = sx * (core + tubeR * Math.cos(v)) * Math.cos(p * u) * breathe;
      const z = sz * (core + tubeR * Math.cos(v)) * Math.sin(p * u) * breathe;
      const y = sy * (0.56 * Math.sin(q * u + t * 0.34) + tubeR * Math.sin(v) * 1.22) * breathe;
      return [x, y, z];
    }

    // 0: Câmara (Poliedro / Toroide Abobadado Hiperbólico com Lobos Dinâmicos)
    const lobes = 3 + Math.round(absAmt * 5);
    const R = 0.60 + (0.18 + absAmt * 0.20) * Math.cos(lobes * u + t * 0.45);
    const r = 0.36 + 0.13 * Math.sin(3 * v - 2 * u + t * 0.78) * fold + absAmt * 0.20 * Math.cos(5 * u + 3 * v);
    const x = sx * (R + r * Math.cos(v)) * Math.cos(u) * breathe;
    const z = sz * (R + r * Math.cos(v)) * Math.sin(u) * breathe;
    const y = sy * (r * Math.sin(v) * 1.24 + 0.22 * Math.sin(lobes * u - t * 0.55) * fold);
    return [x, y, z];
  }

  function project3D(x, y, z, rotY, rotX, cx, cy, fov) {
    const cyR = Math.cos(rotY);
    const syR = Math.sin(rotY);
    const x1 = x * cyR - z * syR;
    const z1 = x * syR + z * cyR;

    const cxR = Math.cos(rotX);
    const sxR = Math.sin(rotX);
    const y2 = y * cxR - z1 * sxR;
    const z2 = y * sxR + z1 * cxR;

    const scale = fov / Math.max(90, fov + z2);
    return { x: cx + x1 * scale, y: cy + y2 * scale, z: z2, scale };
  }

  class SayrBodyPainterlyCanvas {
    constructor(canvas, callbacks = {}) {
      this.canvas = canvas;
      this.ctx = canvas.getContext('2d');
      this.callbacks = callbacks;
      this.viewMode = 'watercolor'; // 'watercolor' (3D Escultura), 'modes' (16 Modos), 'envelope' (Decaimento)
      this.state = {
        geometry: 0, material: 0, blendGeometry: 0, morph: 0, abstraction: 0.1,
        dimX: 1.2, dimY: 0.8, dimZ: 0.5, damping: 0.38, brightness: 0.65,
        resonance: 1.15, durationSec: 1.8, freeze: 0, pitchLock: 0
      };
      this.energy = 0;
      this.smoothEnergy = 0;
      this.modes = new Array(16).fill(0);
      this.ripple = 0;
      this.dragStart = null;
      this.dragMoved = false;
      this.userRotY = 0;
      this.userRotX = 0;

      this.bindPointer();
      this.startLoop();
    }

    updateState(next) {
      Object.assign(this.state, next);
    }

    updateTelemetry(outPeak, modesArr) {
      this.energy = Math.max(0, Math.min(1, Number(outPeak) || 0));
      if (Array.isArray(modesArr) && modesArr.length === 16) {
        for (let i = 0; i < 16; i++) {
          this.modes[i] = this.modes[i] * 0.65 + (Number(modesArr[i]) || 0) * 0.35;
        }
      }
    }

    triggerRipple() {
      this.ripple = 1.0;
    }

    cycleViewMode() {
      const order = ['watercolor', 'modes', 'envelope'];
      this.viewMode = order[(order.indexOf(this.viewMode) + 1) % order.length];
      return this.viewMode;
    }

    bindPointer() {
      this.canvas.addEventListener('pointerdown', (ev) => {
        this.canvas.setPointerCapture(ev.pointerId);
        this.dragStart = { x: ev.clientX, y: ev.clientY, shift: ev.shiftKey };
        this.dragMoved = false;
      });

      this.canvas.addEventListener('pointermove', (ev) => {
        if (!this.dragStart || ev.buttons === 0) return;
        const dx = ev.clientX - this.dragStart.x;
        const dy = ev.clientY - this.dragStart.y;
        if (Math.hypot(dx, dy) > 4) {
          this.dragMoved = true;
          this.dragStart.x = ev.clientX;
          this.dragStart.y = ev.clientY;
          if (ev.shiftKey || ev.altKey) {
            this.userRotY += dx * 0.012;
            this.userRotX = Math.max(-1.1, Math.min(1.1, this.userRotX + dy * 0.012));
          } else {
            this.callbacks.onSculpt?.(dx * 0.014, -dy * 0.014);
          }
        }
      });

      const finish = () => {
        if (this.dragStart && !this.dragMoved) {
          this.triggerRipple();
          this.callbacks.onStrike?.();
        }
        this.dragStart = null;
        this.dragMoved = false;
      };
      this.canvas.addEventListener('pointerup', finish);
      this.canvas.addEventListener('pointercancel', finish);

      this.canvas.addEventListener('wheel', (ev) => {
        ev.preventDefault();
        const dz = ev.deltaY < 0 ? 0.08 : -0.08;
        this.callbacks.onSculptZ?.(dz);
      }, { passive: false });
    }

    startLoop() {
      const tick = (nowMs) => {
        this.draw(nowMs * 0.001);
        requestAnimationFrame(tick);
      };
      requestAnimationFrame(tick);
    }

    draw(nowSec) {
      const dpr = Math.min(window.devicePixelRatio || 1, 2);
      const w = this.canvas.clientWidth || 520;
      const h = this.canvas.clientHeight || 360;
      if (this.canvas.width !== Math.floor(w * dpr) || this.canvas.height !== Math.floor(h * dpr)) {
        this.canvas.width = Math.floor(w * dpr);
        this.canvas.height = Math.floor(h * dpr);
      }

      const ctx = this.ctx;
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      ctx.clearRect(0, 0, w, h);

      this.smoothEnergy = this.smoothEnergy * 0.80 + this.energy * 0.20;
      if (this.ripple > 0.006) this.ripple *= 0.91;
      else this.ripple = 0;

      const light = isLightPaper();
      const matIdx = Math.max(0, Math.min(4, Math.round(this.state.material || 0)));
      const pal = (light ? MAT_PALETTES_LIGHT : MAT_PALETTES_DARK)[matIdx];

      // 1. Fundo de papel matte com grão sutil (sem brilho artificial)
      ctx.fillStyle = light ? '#f4efe6' : '#141210';
      ctx.fillRect(0, 0, w, h);

      if (this.viewMode === 'modes') {
        this.drawModesView(ctx, w, h, pal, light, nowSec);
        return;
      }
      if (this.viewMode === 'envelope') {
        this.drawEnvelopeView(ctx, w, h, pal, light, nowSec);
        return;
      }

      const topH = h * 0.78;
      const cx = w * 0.5;
      const cy = topH * 0.52;
      const chamberR = Math.min(w * 0.41, topH * 0.45);

      const geomA = Math.max(0, Math.min(3, Math.round(this.state.geometry || 0)));
      const blendRaw = Math.max(0, Math.min(4, Math.round(this.state.blendGeometry || 0)));
      const geomB = blendRaw > 0 ? blendRaw - 1 : geomA;
      const morphAmt = Math.max(0, Math.min(1, Number(this.state.morph) || 0));
      const absAmt = Math.max(0, Math.min(1, Number(this.state.abstraction) || 0));
      const dampAmt = Math.max(0.05, Math.min(0.95, Number(this.state.damping) || 0.38));
      const resAmt = Math.max(0, Math.min(2, Number(this.state.resonance) || 1.15));
      const freezeOn = (this.state.freeze || 0) >= 0.5;
      const timeScale = freezeOn ? 0.08 : 1.0;
      const t = nowSec * timeScale;

      // 2. Aro astrolábio gravado a nanquim (matte, traço fino de desenho técnico)
      ctx.save();
      ctx.strokeStyle = pal.ink;
      ctx.globalAlpha = light ? 0.16 : 0.14;
      ctx.lineWidth = 1.0;
      ctx.beginPath();
      ctx.arc(cx, cy, chamberR * 1.02, 0, Math.PI * 2);
      ctx.stroke();

      ctx.globalAlpha = light ? 0.09 : 0.08;
      ctx.setLineDash([3, 5]);
      ctx.beginPath();
      ctx.arc(cx, cy, chamberR * 0.84, 0, Math.PI * 2);
      ctx.stroke();
      ctx.setLineDash([]);

      for (let i = 0; i < 48; i++) {
        const ang = (i / 48) * Math.PI * 2 + t * 0.02;
        const major = i % 12 === 0;
        const r0 = chamberR * (major ? 0.94 : 0.99);
        const r1 = chamberR * (major ? 1.06 : 1.02);
        ctx.globalAlpha = major ? (light ? 0.34 : 0.28) : (light ? 0.14 : 0.12);
        ctx.lineWidth = major ? 1.2 : 0.7;
        ctx.beginPath();
        ctx.moveTo(cx + Math.cos(ang) * r0, cy + Math.sin(ang) * r0);
        ctx.lineTo(cx + Math.cos(ang) * r1, cy + Math.sin(ang) * r1);
        ctx.stroke();
      }

      // Órbitas inclinadas de mutação que crescem com Anomalia
      if (absAmt > 0.04) {
        for (let oi = 0; oi < 2; oi++) {
          ctx.save();
          ctx.translate(cx, cy);
          ctx.rotate((oi === 0 ? 0.18 : -0.24) * t + oi * 1.15);
          ctx.beginPath();
          ctx.ellipse(0, 0, chamberR * (0.94 - oi * 0.14), chamberR * (0.24 + absAmt * 0.20), 0, 0, Math.PI * 2);
          ctx.strokeStyle = oi === 0 ? pal.primary : pal.secondary;
          ctx.globalAlpha = 0.12 + absAmt * 0.22 + this.smoothEnergy * 0.12;
          ctx.lineWidth = 0.9;
          ctx.stroke();
          ctx.restore();
        }
      }
      ctx.restore();

      // 3. Escultura 3D Paramétrica Dupla (Exo-casca + Endo-núcleo contra-rotativo)
      const dimX = Math.max(0.2, Math.min(4.0, Number(this.state.dimX) || 1.2));
      const dimY = Math.max(0.2, Math.min(4.0, Number(this.state.dimY) || 0.8));
      const dimZ = Math.max(0.2, Math.min(4.0, Number(this.state.dimZ) || 0.5));

      const pulseScale = 1 + this.ripple * 0.15 + this.smoothEnergy * 0.12;
      const sx = chamberR * (0.30 + dimX * 0.155) * pulseScale;
      const sy = chamberR * (0.30 + dimY * 0.155) * pulseScale;
      const sz = chamberR * (0.28 + dimZ * 0.155) * pulseScale;
      const fov = Math.max(280, chamberR * 3.2);

      const rotY = t * (0.26 + absAmt * 0.22) + this.userRotY;
      const rotX = 0.38 + Math.sin(t * 0.42) * (0.18 + absAmt * 0.24) + this.userRotX;

      const buildGrid = (scaleMult, rY, rX, uSteps, vSteps, phaseShift) => {
        const grid = [];
        for (let iv = 0; iv <= vSteps; iv++) {
          const v = (iv / vSteps) * Math.PI * 2;
          const row = [];
          const mEnergy = this.modes[iv % 16] || 0;
          for (let iu = 0; iu <= uSteps; iu++) {
            const u = (iu / uSteps) * Math.PI * 2;
            const pA = sampleSurface3D(geomA, u, v, t + phaseShift, sx * scaleMult, sy * scaleMult, sz * scaleMult, absAmt, dampAmt, mEnergy);
            let x = pA[0], y = pA[1], z = pA[2];

            // Fusão Quimérica contínua 3D vértice-a-vértice
            if (morphAmt > 0.005 && geomB !== geomA) {
              const pB = sampleSurface3D(geomB, u, v, t + phaseShift, sx * scaleMult, sy * scaleMult, sz * scaleMult, absAmt, dampAmt, mEnergy);
              x = x * (1 - morphAmt) + pB[0] * morphAmt;
              y = y * (1 - morphAmt) + pB[1] * morphAmt;
              z = z * (1 - morphAmt) + pB[2] * morphAmt;
            }

            // Mutação orgânica de Anomalia + Modos Acústicos ao vivo
            const modeIdx = (iu + iv) % 16;
            const localMode = this.modes[modeIdx] || 0;
            const warp = 1 +
              absAmt * 0.24 * Math.sin(5 * u - 3 * v + t * 2.1 + phaseShift) +
              (localMode * 0.22 + this.ripple * 0.14) * Math.sin(3 * u + 4 * v - nowSec * 5.0);
            x *= warp; y *= warp; z *= warp;

            row.push(project3D(x, y, z, rY, rX, cx, cy, fov));
          }
          grid.push(row);
        }
        return grid;
      };

      const exoGrid = buildGrid(1.0, rotY, rotX, 26, 14, 0);
      const endoGrid = buildGrid(0.48 + resAmt * 0.06, -rotY * 1.38, -rotX * 0.75, 14, 8, 1.7);

      // 3A. Endo-núcleo contra-rotativo (traço de tinta suave)
      ctx.save();
      for (let iv = 0; iv < endoGrid.length - 1; iv++) {
        ctx.beginPath();
        for (let iu = 0; iu < endoGrid[iv].length; iu++) {
          const p = endoGrid[iv][iu];
          if (iu === 0) ctx.moveTo(p.x, p.y);
          else ctx.lineTo(p.x, p.y);
        }
        ctx.strokeStyle = pal.secondary;
        ctx.globalAlpha = 0.20 + absAmt * 0.22 + this.smoothEnergy * 0.14;
        ctx.lineWidth = 0.85;
        ctx.stroke();
      }

      // 3B. Facetas 3D da Exo-casca ordenadas por profundidade (aquarela matte translúcida, zero gloss)
      const quads = [];
      for (let iv = 0; iv < exoGrid.length - 1; iv++) {
        for (let iu = 0; iu < exoGrid[iv].length - 1; iu++) {
          const p00 = exoGrid[iv][iu];
          const p10 = exoGrid[iv][iu + 1];
          const p11 = exoGrid[iv + 1][iu + 1];
          const p01 = exoGrid[iv + 1][iu];
          const avgZ = (p00.z + p10.z + p11.z + p01.z) * 0.25;
          quads.push({ p00, p10, p11, p01, avgZ, iv, iu });
        }
      }
      quads.sort((a, b) => b.avgZ - a.avgZ);

      for (let i = 0; i < quads.length; i++) {
        const q = quads[i];
        const depthNorm = Math.max(0, Math.min(1, 0.55 - q.avgZ / (chamberR * 2.2)));
        ctx.beginPath();
        ctx.moveTo(q.p00.x, q.p00.y);
        ctx.lineTo(q.p10.x, q.p10.y);
        ctx.lineTo(q.p11.x, q.p11.y);
        ctx.lineTo(q.p01.x, q.p01.y);
        ctx.closePath();

        // Preenchimento matte em pigmento translúcido (sem brilho metálico)
        ctx.fillStyle = pal.fill;
        ctx.globalAlpha = 0.35 + depthNorm * 0.55;
        ctx.fill();

        // Contornos de nanquim variáveis pela profundidade 3D
        if (q.iv % 2 === 0 || q.iu % 2 === 0) {
          ctx.strokeStyle = q.iv % 2 === 0 ? pal.primary : pal.ink;
          ctx.globalAlpha = 0.14 + depthNorm * 0.42;
          ctx.lineWidth = 0.55 + depthNorm * 0.95;
          ctx.stroke();
        }
      }

      // 3C. Filamentos harmônicos articulados pelos 16 modos (crescem com Anomalia e Energia)
      const tendrilCount = 6 + Math.round(absAmt * 10);
      const tendrilReach = chamberR * (0.24 + absAmt * 0.62 + this.smoothEnergy * 0.28);
      for (let k = 0; k < tendrilCount; k++) {
        const mVal = this.modes[k % 16] || 0;
        const baseA = (k / tendrilCount) * Math.PI * 2 + t * (0.14 + (k % 2 ? 0.06 : -0.05));
        ctx.beginPath();
        const segs = 12;
        for (let s = 0; s <= segs; s++) {
          const frac = s / segs;
          const r = chamberR * 0.18 + frac * tendrilReach * (0.75 + mVal * 0.65);
          const curl = Math.sin(frac * 5.2 - t * 2.1 + k * 1.5) * (0.12 + absAmt * 0.42) * frac;
          const px = cx + Math.cos(baseA + curl) * r;
          const py = cy + Math.sin(baseA + curl) * r * 0.86;
          if (s === 0) ctx.moveTo(px, py);
          else ctx.lineTo(px, py);
        }
        ctx.strokeStyle = k % 2 === 0 ? pal.primary : pal.secondary;
        ctx.globalAlpha = 0.12 + absAmt * 0.32 + mVal * 0.34;
        ctx.lineWidth = 0.75 + mVal * 1.1;
        ctx.stroke();
      }

      // 3D. Onda de choque física (matte, traço de tinta) ao clicar/excitar
      if (this.ripple > 0.015) {
        const rr = (1 - this.ripple) * chamberR * 1.25 + 14;
        ctx.beginPath();
        ctx.arc(cx, cy, rr, 0, Math.PI * 2);
        ctx.strokeStyle = pal.primary;
        ctx.globalAlpha = this.ripple * 0.55;
        ctx.lineWidth = 1.6;
        ctx.stroke();
      }
      ctx.restore();

      // 4. Faixa inferior minimalista: 16 modos acústicos ao vivo (traços verticais de tinta)
      const stripTop = topH + 6;
      const stripH = h - stripTop - 12;
      if (stripH > 22) {
        ctx.save();
        ctx.strokeStyle = pal.ink;
        ctx.globalAlpha = 0.12;
        ctx.lineWidth = 1;
        ctx.beginPath();
        ctx.moveTo(22, stripTop + stripH);
        ctx.lineTo(w - 22, stripTop + stripH);
        ctx.stroke();

        const usableW = w - 44;
        for (let i = 0; i < 16; i++) {
          const frac = i / 15;
          const px = 22 + frac * usableW;
          const amp = Math.max(0.06, this.modes[i] || 0);
          const barH = amp * (stripH - 6);
          ctx.strokeStyle = i % 2 === 0 ? pal.primary : pal.secondary;
          ctx.globalAlpha = 0.28 + amp * 0.65;
          ctx.lineWidth = 2.4;
          ctx.lineCap = 'round';
          ctx.beginPath();
          ctx.moveTo(px, stripTop + stripH);
          ctx.lineTo(px, stripTop + stripH - barH);
          ctx.stroke();
        }
        ctx.restore();
      }
    }

    drawModesView(ctx, w, h, pal, light) {
      const padX = 34;
      const padY = 44;
      const plotW = w - padX * 2;
      const plotH = h - padY * 2;

      ctx.save();
      ctx.strokeStyle = pal.ink;
      ctx.globalAlpha = 0.14;
      ctx.beginPath();
      ctx.moveTo(padX, padY + plotH);
      ctx.lineTo(padX + plotW, padY + plotH);
      ctx.stroke();

      for (let i = 0; i < 16; i++) {
        const x = padX + (i / 15) * plotW;
        const val = Math.max(0.05, this.modes[i] || 0);
        const barH = val * plotH * 0.92;
        ctx.strokeStyle = i % 2 === 0 ? pal.primary : pal.secondary;
        ctx.globalAlpha = 0.35 + val * 0.65;
        ctx.lineWidth = Math.max(4, plotW / 28);
        ctx.lineCap = 'round';
        ctx.beginPath();
        ctx.moveTo(x, padY + plotH);
        ctx.lineTo(x, padY + plotH - barH);
        ctx.stroke();
      }

      ctx.fillStyle = pal.ink;
      ctx.globalAlpha = 0.55;
      ctx.font = '11px -apple-system, BlinkMacSystemFont, sans-serif';
      ctx.fillText('16 Modos Ressonantes ao Vivo (Graves → Agudos)', padX, padY - 14);
      ctx.restore();
    }

    drawEnvelopeView(ctx, w, h, pal) {
      const padX = 34;
      const padY = 44;
      const plotW = w - padX * 2;
      const plotH = h - padY * 2;
      const damp = Math.max(0.05, Math.min(0.95, Number(this.state.damping) || 0.38));
      const dur = Math.max(0.2, Math.min(6.0, Number(this.state.durationSec) || 1.8));

      ctx.save();
      ctx.strokeStyle = pal.ink;
      ctx.globalAlpha = 0.14;
      ctx.beginPath();
      ctx.moveTo(padX, padY + plotH);
      ctx.lineTo(padX + plotW, padY + plotH);
      ctx.stroke();

      const drawCurve = (decayRate, color, alpha) => {
        ctx.beginPath();
        for (let i = 0; i <= 80; i++) {
          const frac = i / 80;
          const y = Math.exp(-frac * decayRate);
          const px = padX + frac * plotW;
          const py = padY + plotH - y * plotH * 0.88;
          if (i === 0) ctx.moveTo(px, py);
          else ctx.lineTo(px, py);
        }
        ctx.strokeStyle = color;
        ctx.globalAlpha = alpha;
        ctx.lineWidth = 2.0;
        ctx.stroke();
      };

      drawCurve(1.4 + damp * 3.5, pal.primary, 0.85);
      drawCurve(2.2 + damp * 5.2, pal.secondary, 0.62);

      ctx.fillStyle = pal.ink;
      ctx.globalAlpha = 0.55;
      ctx.font = '11px -apple-system, BlinkMacSystemFont, sans-serif';
      ctx.fillText(`Curva de Decaimento Modal (Cauda ${dur.toFixed(1)}s · Amortecimento ${Math.round(damp * 100)}%)`, padX, padY - 14);
      ctx.restore();
    }
  }

  window.SayrBodyPainterlyCanvas = SayrBodyPainterlyCanvas;
})();
