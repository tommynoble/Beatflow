/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

export type DrumInstrument = 'KICK' | 'SNARE' | 'HI-HAT' | 'PERC';

export interface StepState {
  active: boolean;
  velocity: number; // 0.0 to 1.0 representing hit strength
}

export interface DrumTrack {
  id: DrumInstrument;
  name: string;
  steps: StepState[];
  mute: boolean;
  solo: boolean;
  colorAccent: string;
}

export type GenreProfile = 'MELODIC TRAP' | 'TECHNO CORE' | 'SYNTHWAVE 84' | 'LOFI CHILL' | 'BOOM BAP';

export interface BeatPreset {
  genre: GenreProfile;
  bpm: number;
  complexity: number;
  groove: number;
  patterns: Record<DrumInstrument, number[]>; // Indices representing active beats
}
