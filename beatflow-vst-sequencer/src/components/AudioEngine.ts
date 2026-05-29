/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

import { DrumInstrument, DrumTrack } from '../types';

class AudioEngine {
  private ctx: AudioContext | null = null;
  private masterGain: GainNode | null = null;
  private noiseBuffer: AudioBuffer | null = null;

  // Custom uploaded samples state
  public customBuffers: { [key in DrumInstrument]?: AudioBuffer } = {};
  public customBufferNames: { [key in DrumInstrument]?: string } = {};

  constructor() {
    // Context is created lazily on first user interaction (click, play, etc.)
  }

  public initContext() {
    if (this.ctx) return;
    const AudioContextClass = window.AudioContext || (window as any).webkitAudioContext;
    if (!AudioContextClass) return;

    try {
      this.ctx = new AudioContextClass();
      this.masterGain = this.ctx.createGain();
      this.masterGain.gain.setValueAtTime(0.5, this.ctx.currentTime);
      this.masterGain.connect(this.ctx.destination);
      this.createNoiseBuffer();
    } catch (e) {
      console.warn("AudioEngine: Web Audio initialisation failed", e);
    }
  }

  public getContext(): AudioContext | null {
    this.initContext();
    return this.ctx;
  }

  public setCustomBuffer(instrument: DrumInstrument, buffer: AudioBuffer, filename: string) {
    this.customBuffers[instrument] = buffer;
    this.customBufferNames[instrument] = filename;
  }

  public clearCustomBuffer(instrument: DrumInstrument) {
    delete this.customBuffers[instrument];
    delete this.customBufferNames[instrument];
  }

  private createNoiseBuffer() {
    if (!this.ctx) return;
    const bufferSize = this.ctx.sampleRate * 2; // 2 seconds of noise
    this.noiseBuffer = this.ctx.createBuffer(1, bufferSize, this.ctx.sampleRate);
    const data = this.noiseBuffer.getChannelData(0);
    for (let i = 0; i < bufferSize; i++) {
      data[i] = Math.random() * 2 - 1;
    }
  }

  public setMasterVolume(pct: number) {
    this.initContext();
    if (!this.ctx || !this.masterGain) return;
    try {
      const now = this.ctx.currentTime;
      const val = Math.max(0, Math.min(1, pct));
      this.masterGain.gain.setTargetAtTime(val * 0.7, now, 0.05);
    } catch (e) {}
  }

  // Master Triggers Router - triggers either a custom uploaded wave file of the correct sample rate or synthetic physical simulation
  public playTrack(instrument: DrumInstrument, velocity = 1.0, time?: number, customCtx?: BaseAudioContext, customDest?: AudioNode, customNoiseBuffer?: AudioBuffer) {
    const ctx = customCtx || this.ctx;
    const dest = customDest || this.masterGain;
    if (!ctx || !dest) return;
    const now = time !== undefined ? time : ctx.currentTime;

    const customBuf = this.customBuffers[instrument];
    if (customBuf) {
      try {
        const source = ctx.createBufferSource();
        source.buffer = customBuf;
        
        const gainNode = ctx.createGain();
        gainNode.gain.setValueAtTime(velocity, now);
        
        source.connect(gainNode);
        gainNode.connect(dest);
        source.start(now);
      } catch (e) {
        console.error(`AudioEngine: Sample playback failed for ${instrument}`, e);
      }
    } else {
      // Direct high-fidelity synthesized fallbacks
      if (instrument === 'KICK') {
        this.playKick(velocity, time, ctx, dest);
      } else if (instrument === 'SNARE') {
        this.playSnare(velocity, time, ctx, dest, customNoiseBuffer);
      } else if (instrument === 'HI-HAT') {
        this.playHiHat(velocity, time, ctx, dest, customNoiseBuffer);
      } else if (instrument === 'PERC') {
        this.playPerc(velocity, time, ctx, dest);
      }
    }
  }

  // 1. Synthesize heavy TRAP / TECHNO Kick Drum
  public playKick(velocity = 1.0, time?: number, customCtx?: BaseAudioContext, customDest?: AudioNode) {
    const ctx = customCtx || this.ctx;
    const dest = customDest || this.masterGain;
    if (!ctx || !dest) return;

    try {
      const now = time !== undefined ? time : ctx.currentTime;
      const osc = ctx.createOscillator();
      const gainNode = ctx.createGain();

      osc.type = 'triangle';
      
      // Deep sub sweep frequency (Start high like 150Hz and fall down swiftly to 44Hz)
      osc.frequency.setValueAtTime(160, now);
      osc.frequency.exponentialRampToValueAtTime(45, now + 0.12);

      // Volume envelope
      gainNode.gain.setValueAtTime(velocity * 0.9, now);
      gainNode.gain.exponentialRampToValueAtTime(0.001, now + 0.28);

      // Distort slightly to make it punchy
      const shaper = ctx.createWaveShaper();
      shaper.curve = this.makeDistortionCurve(15);

      osc.connect(shaper);
      shaper.connect(gainNode);
      gainNode.connect(dest);

      osc.start(now);
      osc.stop(now + 0.3);
    } catch (e) {
      console.error(e);
    }
  }

  // 2. Synthesize snappy trap/hiphop Snare with Noise envelope
  public playSnare(velocity = 1.0, time?: number, customCtx?: BaseAudioContext, customDest?: AudioNode, customNoiseBuffer?: AudioBuffer) {
    const ctx = customCtx || this.ctx;
    const dest = customDest || this.masterGain;
    const noiseBuf = customNoiseBuffer || this.noiseBuffer;
    if (!ctx || !dest) return;

    try {
      const now = time !== undefined ? time : ctx.currentTime;

      // Snare consists of a "Snap" (triangle wave) and a "Sizzle" (noise)
      
      // Snap Component
      const snapOsc = ctx.createOscillator();
      const snapGain = ctx.createGain();
      snapOsc.type = 'triangle';
      snapOsc.frequency.setValueAtTime(180, now);
      snapOsc.frequency.exponentialRampToValueAtTime(100, now + 0.08);

      snapGain.gain.setValueAtTime(velocity * 0.35, now);
      snapGain.gain.exponentialRampToValueAtTime(0.001, now + 0.1);

      snapOsc.connect(snapGain);
      snapGain.connect(dest);

      snapOsc.start(now);
      snapOsc.stop(now + 0.12);

      // Sizzle Noise Component
      if (noiseBuf) {
        const noiseNode = ctx.createBufferSource();
        noiseNode.buffer = noiseBuf;

        const noiseFilter = ctx.createBiquadFilter();
        noiseFilter.type = 'bandpass';
        noiseFilter.frequency.setValueAtTime(1100, now);

        const noiseGain = ctx.createGain();
        noiseGain.gain.setValueAtTime(velocity * 0.45, now);
        noiseGain.gain.exponentialRampToValueAtTime(0.001, now + 0.18);

        noiseNode.connect(noiseFilter);
        noiseFilter.connect(noiseGain);
        noiseGain.connect(dest);

        noiseNode.start(now);
        noiseNode.stop(now + 0.2);
      }
    } catch (e) {
      console.error(e);
    }
  }

  // 3. Synthesize sharp metallic Hihat
  public playHiHat(velocity = 1.0, time?: number, customCtx?: BaseAudioContext, customDest?: AudioNode, customNoiseBuffer?: AudioBuffer) {
    const ctx = customCtx || this.ctx;
    const dest = customDest || this.masterGain;
    const noiseBuf = customNoiseBuffer || this.noiseBuffer;
    if (!ctx || !dest || !noiseBuf) return;

    try {
      const now = time !== undefined ? time : ctx.currentTime;

      // High-passed white noise generates the bright sizzle
      const source = ctx.createBufferSource();
      source.buffer = noiseBuf;

      const filter = ctx.createBiquadFilter();
      filter.type = 'highpass';
      filter.frequency.setValueAtTime(7500, now);

      const gain = ctx.createGain();
      gain.gain.setValueAtTime(velocity * 0.25, now);
      // Extremely tight exponential decay
      gain.gain.exponentialRampToValueAtTime(0.001, now + 0.05);

      source.connect(filter);
      filter.connect(gain);
      gain.connect(dest);

      source.start(now);
      source.stop(now + 0.08);
    } catch (e) {
      console.error(e);
    }
  }

  // 4. Synthesize RimShot / Bongo percussion
  public playPerc(velocity = 1.0, time?: number, customCtx?: BaseAudioContext, customDest?: AudioNode) {
    const ctx = customCtx || this.ctx;
    const dest = customDest || this.masterGain;
    if (!ctx || !dest) return;

    try {
      const now = time !== undefined ? time : ctx.currentTime;
      const osc = ctx.createOscillator();
      const gain = ctx.createGain();

      osc.type = 'sine';
      osc.frequency.setValueAtTime(480, now);
      osc.frequency.exponentialRampToValueAtTime(320, now + 0.06);

      gain.gain.setValueAtTime(velocity * 0.38, now);
      gain.gain.exponentialRampToValueAtTime(0.001, now + 0.12);

      osc.connect(gain);
      gain.connect(dest);

      osc.start(now);
      osc.stop(now + 0.15);
    } catch (e) {
      console.error(e);
    }
  }

  // Utility to create a mild wave distortion curve for beefier kicks
  private makeDistortionCurve(amount: number) {
    const k = typeof amount === 'number' ? amount : 50;
    const n_samples = 44100;
    const curve = new Float32Array(n_samples);
    const deg = Math.PI / 180;
    for (let i = 0; i < n_samples; ++i) {
      const x = (i * 2) / n_samples - 1;
      curve[i] = ((3 + k) * x * 20 * deg) / (Math.PI + k * Math.abs(x));
    }
    return curve;
  }

  // Tactile button click feel
  public triggerClick() {
    this.initContext();
    if (!this.ctx || !this.masterGain) return;
    try {
      const now = this.ctx.currentTime;
      const osc = this.ctx.createOscillator();
      const gain = this.ctx.createGain();
      osc.type = 'sine';
      osc.frequency.setValueAtTime(1200, now);
      gain.gain.setValueAtTime(0.03, now);
      gain.gain.exponentialRampToValueAtTime(0.001, now + 0.02);
      osc.connect(gain);
      gain.connect(this.masterGain);
      osc.start(now);
      osc.stop(now + 0.03);
    } catch (e) {}
  }

  // Multi-Track Offline Audio Renderer (Sample-Accurate Faster-Than-Realtime)
  public async renderSequenceOffline(tracks: DrumTrack[], bpm: number, groove: number): Promise<AudioBuffer> {
    const sampleRate = 44100;
    const tempo = bpm;
    const secondsPerBeat = 60.0 / tempo;
    const sixteenthSec = secondsPerBeat / 4;
    const totalSteps = 32;
    const totalDuration = totalSteps * sixteenthSec;

    // Create standard Offline Audio Context with 2 output channels
    const offlineCtx = new OfflineAudioContext(2, Math.ceil(sampleRate * (totalDuration + 0.5)), sampleRate);

    // Create rendering master gain node
    const offlineMasterGain = offlineCtx.createGain();
    offlineMasterGain.gain.setValueAtTime(0.8, 0); // Normalized target rendering volume
    offlineMasterGain.connect(offlineCtx.destination);

    // Generate local offline noise buffer for Snares and Hi-Hats
    const noiseBuf = offlineCtx.createBuffer(1, sampleRate * 2, sampleRate);
    const noiseData = noiseBuf.getChannelData(0);
    for (let i = 0; i < noiseBuf.length; i++) {
      noiseData[i] = Math.random() * 2 - 1;
    }

    const evenStepDelay = (groove / 100) * 0.08 * sixteenthSec;

    // Iterate and schedule all active triggers across the 32-step sequencer row
    for (let s = 0; s < totalSteps; s++) {
      let time = s * sixteenthSec;
      if (s % 2 === 1) {
        time += evenStepDelay;
      }

      const hasSolo = tracks.some(t => t.solo);

      tracks.forEach(track => {
        if (track.mute) return;
        if (hasSolo && !track.solo) return;

        const step = track.steps[s];
        if (step && step.active) {
          const velocity = step.velocity;
          // Trigger sample-accurate play event routed to offline context
          this.playTrack(track.id, velocity, time, offlineCtx, offlineMasterGain, noiseBuf);
        }
      });
    }

    return await offlineCtx.startRendering();
  }
}

// Low-latency AudioBuffer-to-WAV encoder (16-bit Signed PCM CD-Quality Stereo)
export function bufferToWav(buffer: AudioBuffer): Blob {
  const numOfChan = buffer.numberOfChannels;
  const sampleRate = buffer.sampleRate;
  const format = 1; // standard PCM
  const bitDepth = 16;
  
  let result;
  if (numOfChan === 2) {
    // Interleaved stereo samples
    const left = buffer.getChannelData(0);
    const right = buffer.getChannelData(1);
    const len = left.length;
    result = new Float32Array(len * 2);
    for (let i = 0; i < len; i++) {
      result[i * 2] = left[i];
      result[i * 2 + 1] = right[i];
    }
  } else {
    result = buffer.getChannelData(0);
  }

  const bufferArr = new ArrayBuffer(44 + result.length * 2);
  const view = new DataView(bufferArr);

  // Write WAve RIFF Header chunks
  const writeString = (offset: number, string: string) => {
    for (let i = 0; i < string.length; i++) {
      view.setUint8(offset + i, string.charCodeAt(i));
    }
  };

  writeString(0, 'RIFF');
  view.setUint32(4, 36 + result.length * 2, true);
  writeString(8, 'WAVE');
  writeString(12, 'fmt ');
  view.setUint32(16, 16, true);
  view.setUint16(20, format, true);
  view.setUint16(22, numOfChan, true);
  view.setUint32(24, sampleRate, true);
  view.setUint32(28, sampleRate * numOfChan * (bitDepth / 8), true);
  view.setUint16(32, numOfChan * (bitDepth / 8), true);
  view.setUint16(34, bitDepth, true);
  writeString(36, 'data');
  view.setUint32(40, result.length * 2, true);

  // Convert floats to 16-bit Signed Integers [-32768, 32767]
  let offset = 44;
  for (let i = 0; i < result.length; i++) {
    // Clamping limits to buffer-range
    let s = Math.max(-1, Math.min(1, result[i]));
    let sample = s < 0 ? s * 0x8000 : s * 0x7FFF;
    view.setInt16(offset, sample, true);
    offset += 2;
  }

  return new Blob([bufferArr], { type: 'audio/wav' });
}

export const audioEngine = new AudioEngine();
