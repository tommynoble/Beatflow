/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

import { DrumTrack } from '../types';

/**
 * Creates a binary Standard MIDI File (SMF) representation of the sequence
 */
export function exportMidiFile(tracks: DrumTrack[], bpm: number): Blob {
  // MIDI pitch numbers for General MIDI drum instruments:
  // KICK: 36 (Bass Drum 1)
  // SNARE: 38 (Acoustic Snare)
  // HI-HAT: 42 (Closed Hi Hat)
  // PERC: 75 (Claves) or 60 (Bongo/High Conga)
  const pitchMap: Record<string, number> = {
    'KICK': 36,
    'SNARE': 38,
    'HI-HAT': 42,
    'PERC': 60
  };

  const ticksPerQuarter = 96; // 96 ticks per quarter note
  const stepDurationTicks = ticksPerQuarter / 4; // 16th note step = 24 ticks

  const trackEvents: number[] = [];

  // 1. Add Tempo Meta Event: 0xFF 0x51 0x03 [3 bytes microseconds per quarter]
  const tempoMicros = Math.round(60000000 / bpm);
  trackEvents.push(
    0x00, // Delta time 0
    0xFF, 0x51, 0x03,
    (tempoMicros >> 16) & 0xFF,
    (tempoMicros >> 8) & 0xFF,
    tempoMicros & 0xFF
  );

  // Maintain delta-time pointer.
  // Each event is written as a delta-time in Variable-Length Quantity (VLQ).
  let lastAbsoluteTick = 0;

  // We aggregate all active hits from the step matrix sorted by absolute step time
  interface MidiHit {
    tick: number;
    pitch: number;
    velocity: number;
  }

  const hits: MidiHit[] = [];

  tracks.forEach(track => {
    const pitch = pitchMap[track.id] || 36;
    track.steps.forEach((step, stepIdx) => {
      if (step.active && !track.mute) {
        const absoluteTick = stepIdx * stepDurationTicks;
        hits.push({
          tick: absoluteTick,
          pitch,
          velocity: Math.floor(step.velocity * 127)
        });
      }
    });
  });

  // Sort hits by absolute ticks so we can construct incremental deltas
  hits.sort((a, b) => a.tick - b.tick);

  // Add notes (note on/off pairs) to track events
  let currentTick = 0;

  hits.forEach(hit => {
    // Delta-time since last event
    let delta = hit.tick - currentTick;
    writeVLQ(trackEvents, delta);
    
    // Note On (Channel 10 is the drum channel = 0x99)
    trackEvents.push(0x99, hit.pitch, hit.velocity);

    // Dynamic note off slightly after the tick
    delta = 12; // short sound duration tick
    writeVLQ(trackEvents, delta);
    
    // Note Off (Channel 10 = 0x89)
    trackEvents.push(0x89, hit.pitch, 0);

    currentTick = hit.tick + delta;
  });

  // End of Track Meta Event (0xFF 0x2F 0x00)
  writeVLQ(trackEvents, 48); // delta
  trackEvents.push(0xFF, 0x2F, 0x00);

  // Build complete standard SMF header
  const header = [
    0x4D, 0x54, 0x68, 0x64, // "MThd"
    0x00, 0x00, 0x00, 0x06, // Header length ( zawsze 6)
    0x00, 0x00,             // Format 0 (single track multi-channel)
    0x00, 0x01,             // 1 track
    0x00, ticksPerQuarter   // Division (ticks per quarter note)
  ];

  const trackHeader = [
    0x4D, 0x54, 0x72, 0x6B, // "MTrk"
    (trackEvents.length >> 24) & 0xFF,
    (trackEvents.length >> 16) & 0xFF,
    (trackEvents.length >> 8) & 0xFF,
    trackEvents.length & 0xFF
  ];

  const fileBytes = new Uint8Array(header.concat(trackHeader).concat(trackEvents));
  return new Blob([fileBytes], { type: 'audio/midi' });
}

// Variable Length Quantity helper for MIDI bytes
function writeVLQ(output: number[], value: number) {
  let buffer = value & 0x7F;
  while ((value >>= 7) > 0) {
    buffer <<= 8;
    buffer |= ((value & 0x7F) | 0x80);
  }
  while (true) {
    output.push(buffer & 0xFF);
    if (buffer & 0x80) {
      buffer >>>= 8;
    } else {
      break;
    }
  }
}
