/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

import React, { useState, useEffect, useRef, useCallback } from 'react';
import JSZip from 'jszip';
import { 
  DrumTrack, 
  DrumInstrument, 
  GenreProfile, 
  BeatPreset 
} from './types';
import { audioEngine, bufferToWav } from './components/AudioEngine';
import { exportMidiFile } from './components/MidiExporter';
import { 
  KickIcon, 
  SnareIcon, 
  HiHatIcon, 
  PercIcon 
} from './components/InstrumentSymbols';
import { 
  getCMakeLists,
  getSynthEngineH,
  getPluginProcessorH,
  getPluginProcessorCPP,
  getPluginEditorH,
  getPluginEditorCPP,
  getBeatFlowLookAndFeelH
} from './components/JuceTemplates';
import { 
  Play, 
  Square, 
  Cloud, 
  Volume2, 
  Music,
  Download,
  Terminal,
  RefreshCw,
  Info,
  Maximize2,
  ChevronDown,
  Code2,
  Copy,
  Check,
  FileCode,
  FolderOpen,
  ArrowUpRight,
  Sparkles,
  X
} from 'lucide-react';

// Establish five professional presets dynamic to Complexity sliders
const BEAT_PRESETS: Record<GenreProfile, BeatPreset> = {
  'MELODIC TRAP': {
    genre: 'MELODIC TRAP',
    bpm: 140,
    complexity: 70,
    groove: 50,
    patterns: {
      KICK: [1, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0],
      SNARE: [0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1],
      'HI-HAT': [1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 0, 1, 1, 1, 0],
      PERC: [0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0]
    }
  },
  'TECHNO CORE': {
    genre: 'TECHNO CORE',
    bpm: 126,
    complexity: 50,
    groove: 15,
    patterns: {
      KICK: [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0],
      SNARE: [0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0],
      'HI-HAT': [0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 1],
      PERC: [1, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0]
    }
  },
  'SYNTHWAVE 84': {
    genre: 'SYNTHWAVE 84',
    bpm: 110,
    complexity: 60,
    groove: 30,
    patterns: {
      KICK: [1, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 1, 0],
      SNARE: [0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0],
      'HI-HAT': [1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1],
      PERC: [0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0]
    }
  },
  'LOFI CHILL': {
    genre: 'LOFI CHILL',
    bpm: 82,
    complexity: 40,
    groove: 75,
    patterns: {
      KICK: [1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0],
      SNARE: [0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0],
      'HI-HAT': [1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 1, 0],
      PERC: [0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0]
    }
  },
  'BOOM BAP': {
    genre: 'BOOM BAP',
    bpm: 91,
    complexity: 80,
    groove: 65,
    patterns: {
      KICK: [1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1],
      SNARE: [0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0],
      'HI-HAT': [1, 0, 1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1],
      PERC: [0, 0, 1, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0]
    }
  }
};

export default function App() {
  const [genre, setGenre] = useState<GenreProfile>('MELODIC TRAP');
  const [bpm, setBpm] = useState<number>(140);
  const [complexity, setComplexity] = useState<number>(70);
  const [groove, setGroove] = useState<number>(50);
  const [isPlaying, setIsPlaying] = useState<boolean>(false);
  const [activeStep, setActiveStep] = useState<number>(-1);
  const [volume, setVolume] = useState<number>(0.75);
  const [isCloudSynced, setIsCloudSynced] = useState<boolean>(true);
  const [isGenreDropdownOpen, setIsGenreDropdownOpen] = useState<boolean>(false);
  const [exporting, setExporting] = useState<boolean>(false);
  const [bouncing, setBouncing] = useState<boolean>(false);
  const [log, setLog] = useState<string>('CONSOLE: System ready. Sequence synced to DAW midi channel 10.');

  // JUCE Workbench States
  const [showJuceVisualizer, setShowJuceVisualizer] = useState<boolean>(true); // Start true to immediately reveal the incredible JUCE C++ workspace!
  const [selectedJuceFile, setSelectedJuceFile] = useState<string>('PluginProcessor.cpp');
  const [copied, setCopied] = useState<boolean>(false);
  const [zipping, setZipping] = useState<boolean>(false);

  // Pagination & Auto-Scroll (Follow Playhead) states
  const [activePage, setActivePage] = useState<'A' | 'B'>('A');
  const [autoScroll, setAutoScroll] = useState<boolean>(true);

  // Custom audio upload states
  const [draggedOverTrack, setDraggedOverTrack] = useState<DrumInstrument | null>(null);
  const [customSampleNames, setCustomSampleNames] = useState<Record<DrumInstrument, string | null>>({
    KICK: null,
    SNARE: null,
    'HI-HAT': null,
    PERC: null
  });
  const fileInputRefs = useRef<Record<string, HTMLInputElement | null>>({});

  // Create initial track states filled with custom velocities (length 32 for double measures)
  const [tracks, setTracks] = useState<DrumTrack[]>([
    { id: 'KICK', name: 'KICK', steps: Array(32).fill(null).map(() => ({ active: false, velocity: 0.85 })), mute: false, solo: false, colorAccent: '#76D2B6' },
    { id: 'SNARE', name: 'SNARE', steps: Array(32).fill(null).map(() => ({ active: false, velocity: 0.75 })), mute: false, solo: false, colorAccent: '#FF3333' },
    { id: 'HI-HAT', name: 'HI-HAT', steps: Array(32).fill(null).map(() => ({ active: false, velocity: 0.65 })), mute: false, solo: false, colorAccent: '#FFAA22' },
    { id: 'PERC', name: 'PERC', steps: Array(32).fill(null).map(() => ({ active: false, velocity: 0.50 })), mute: false, solo: false, colorAccent: '#76D2B6' }
  ]);

  const schedulerTimerRef = useRef<number | null>(null);
  const nextNoteTimeRef = useRef<number>(0);
  const currentStepRef = useRef<number>(0);

  // Sync controls of preset on mount and index updates
  const loadPresetPattern = useCallback((selectedGenre: GenreProfile) => {
    const preset = BEAT_PRESETS[selectedGenre];
    setBpm(preset.bpm);
    setComplexity(preset.complexity);
    setGroove(preset.groove);
    
    setTracks(prevTracks => prevTracks.map(track => {
      const activeArray = preset.patterns[track.id] || [];
      return {
        ...track,
        steps: Array(32).fill(null).map((_, idx) => {
          const isActive = activeArray[idx % 16] === 1;
          return {
            active: isActive,
            velocity: isActive ? (track.id === 'KICK' ? 0.9 : track.id === 'SNARE' ? 0.75 : 0.6) : 0
          };
        })
      };
    }));
    setLog(`LOAD PRESET: aligned 32-step pattern matrix to genre '${selectedGenre}' @ ${preset.bpm} BPM (measure duplicated for continuous groove)`);
  }, []);

  useEffect(() => {
    loadPresetPattern('MELODIC TRAP');
  }, [loadPresetPattern]);

  // Handle master volume adjustments in synthesizer
  useEffect(() => {
    audioEngine.setMasterVolume(volume);
  }, [volume]);

  // Clock Scheduler for precise sequencing
  // We schedule audio notes slightly in advance with setTimeout to avoid frame lag
  const triggerStepNotes = useCallback((stepIdx: number, time: number) => {
    // Check solo states
    const hasSolo = tracks.some(t => t.solo);

    tracks.forEach(track => {
      if (track.mute) return;
      if (hasSolo && !track.solo) return;

      const step = track.steps[stepIdx];
      if (step && step.active) {
        audioEngine.playTrack(track.id, step.velocity);
      }
    });
  }, [tracks]);

  // Adjust timing using Complexity (procedurally alters the density of hits in real time!)
  useEffect(() => {
    // Complexity algorithm: if complexity drops below 40%, remove syncopated sub-beats
    // If complexity moves above 80%, add double snare ghost hits or fast hihat rolls
    setTracks(prev => prev.map(track => {
      return {
        ...track,
        steps: track.steps.map((step, idx) => {
          let shouldBeActive = step.active;

          // Trap Hihat roll logic at complexity > 80% on fast beat intervals
          if (track.id === 'HI-HAT' && complexity > 80 && idx % 4 === 3) {
            shouldBeActive = true;
          }
          // Remove sub-beats at low complexity < 35%
          if (complexity < 35 && idx % 4 !== 0) {
            shouldBeActive = false;
          }
          // Algorithmic fill patterns for PERC based on mid-high complexity
          if (track.id === 'PERC' && complexity > 75 && idx === 11) {
            shouldBeActive = true;
          }

          return { ...step, active: shouldBeActive };
        })
      };
    }));
  }, [complexity]);

  // Run scheduler loop
  useEffect(() => {
    if (!isPlaying) {
      if (schedulerTimerRef.current) {
        clearInterval(schedulerTimerRef.current);
        schedulerTimerRef.current = null;
      }
      setActiveStep(-1);
      return;
    }

    audioEngine.initContext();
    currentStepRef.current = 0;
    nextNoteTimeRef.current = 0;

    const intervalTimeMs = 25; // poll rapidly for high accuracy schedule
    const scheduleAheadTimeSeconds = 0.1; // schedule 100ms in advance
    let isFirstStep = true;

    const scheduler = () => {
      const tempo = bpm;
      const secondsPerBeat = 60.0 / tempo;
      const sixteenthNoteDurationSeconds = secondsPerBeat / 4; // 16th note steps

      // Introduce micro Groove timing swing parameter (0% - 100%)
      // Delays even steps to yield typical swing shuffle MPC-feel
      const evenStepGrooveDelay = (groove / 100) * 0.08 * sixteenthNoteDurationSeconds;

      if (isFirstStep) {
        nextNoteTimeRef.current = window.performance.now() / 1000;
        isFirstStep = false;
      }

      while (nextNoteTimeRef.current < (window.performance.now() / 1000) + scheduleAheadTimeSeconds) {
        const stepToPlay = currentStepRef.current;
        let playTime = nextNoteTimeRef.current;

        // Apply visual and auditory delay for even swings
        if (stepToPlay % 2 === 1) {
          playTime += evenStepGrooveDelay;
        }

        // Schedule event
        setTimeout(() => {
          if (isPlaying) {
            setActiveStep(stepToPlay);
            triggerStepNotes(stepToPlay, playTime);
            if (autoScroll) {
              if (stepToPlay < 16) {
                setActivePage('A');
              } else {
                setActivePage('B');
              }
            }
          }
        }, Math.max(0, (playTime - (window.performance.now() / 1000)) * 1000));

        // Move timeline forward
        nextNoteTimeRef.current += sixteenthNoteDurationSeconds;
        currentStepRef.current = (currentStepRef.current + 1) % 32;
      }
    };

    schedulerTimerRef.current = window.setInterval(scheduler, intervalTimeMs);

    return () => {
      if (schedulerTimerRef.current) {
        clearInterval(schedulerTimerRef.current);
      }
    };
  }, [isPlaying, bpm, groove, triggerStepNotes, autoScroll]);

  // Step Interaction Modifiers
  const toggleStep = (trackId: DrumInstrument, idx: number) => {
    setTracks(prev => prev.map(t => {
      if (t.id === trackId) {
        const updatedSteps = [...t.steps];
        const prevActive = updatedSteps[idx].active;
        updatedSteps[idx] = {
          active: !prevActive,
          velocity: !prevActive ? (trackId === 'KICK' ? 0.9 : 0.70) : 0
        };
        audioEngine.playKick(0.3); // play faint tactile feedback tap on grid touch
        return { ...t, steps: updatedSteps };
      }
      return t;
    }));
  };

  // Drag over velocity adjuster: click and scroll or shift horizontal scroll to update hit dynamic
  const adjustVelocity = (trackId: DrumInstrument, idx: number, value: number) => {
    setTracks(prev => prev.map(t => {
      if (t.id === trackId) {
        const updatedSteps = [...t.steps];
        updatedSteps[idx] = {
          ...updatedSteps[idx],
          velocity: Math.max(0.1, Math.min(1.0, value))
        };
        return { ...t, steps: updatedSteps };
      }
      return t;
    }));
  };

  // Midi export trigger (saves actual SMF binary MIDI file directly!)
  const handleExportMIDI = () => {
    setExporting(true);
    setLog("MIDI INTEGRATION: Compiling step arrays into Standard MIDI binary chunk...");
    audioEngine.triggerClick();

    setTimeout(() => {
      try {
        const blob = exportMidiFile(tracks, bpm);
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        // e.g. melodic-trap-sequence.mid
        const cleanName = genre.toLowerCase().replace(' ', '-');
        a.download = `beatflow-${cleanName}.mid`;
        document.body.appendChild(a);
        a.click();
        document.body.removeChild(a);
        URL.revokeObjectURL(url);
        
        setLog(`MIDI EXCELLED: downloaded MIDI pattern 'beatflow-${cleanName}.mid' successfully.`);
      } catch (err) {
        console.error(err);
        setLog("MIDI ERROR: Failed to compress sequence binary.");
      } finally {
        setExporting(false);
      }
    }, 850);
  };

  // JUCE Code Compiler & Exporter handlers:
  const getSelectedCodeContent = useCallback(() => {
    switch (selectedJuceFile) {
      case 'CMakeLists.txt':
        return getCMakeLists(bpm, genre);
      case 'SynthEngine.h':
        return getSynthEngineH();
      case 'PluginProcessor.h':
        return getPluginProcessorH();
      case 'PluginProcessor.cpp':
        return getPluginProcessorCPP(tracks, bpm);
      case 'PluginEditor.h':
        return getPluginEditorH();
      case 'PluginEditor.cpp':
        return getPluginEditorCPP();
      case 'BeatFlowLookAndFeel.h':
        return getBeatFlowLookAndFeelH();
      default:
        return '';
    }
  }, [selectedJuceFile, bpm, genre, tracks]);

  const handleCopyCode = () => {
    audioEngine.triggerClick();
    navigator.clipboard.writeText(getSelectedCodeContent());
    setCopied(true);
    setLog(`CLIPBOARD: Copied ${selectedJuceFile} content safely to system buffer.`);
    setTimeout(() => setCopied(false), 2000);
  };

  const handleDownloadJuceZip = async () => {
    audioEngine.triggerClick();
    setZipping(true);
    setLog("JUCE COMPILER: Staging C++ DSP files and CMake structures in virtual ZIP archive...");
    
    try {
      const zip = new JSZip();
      
      // CMake header
      zip.file("CMakeLists.txt", getCMakeLists(bpm, genre));
      
      // Source code subfolder
      const sourceFolder = zip.folder("Source");
      if (sourceFolder) {
        sourceFolder.file("SynthEngine.h", getSynthEngineH());
        sourceFolder.file("PluginProcessor.h", getPluginProcessorH());
        sourceFolder.file("PluginProcessor.cpp", getPluginProcessorCPP(tracks, bpm));
        sourceFolder.file("PluginEditor.h", getPluginEditorH());
        sourceFolder.file("PluginEditor.cpp", getPluginEditorCPP());
        sourceFolder.file("BeatFlowLookAndFeel.h", getBeatFlowLookAndFeelH());
      }
      
      const zipBlob = await zip.generateAsync({ type: "blob" });
      const url = URL.createObjectURL(zipBlob);
      const a = document.createElement("a");
      a.href = url;
      a.download = `BeatFlow_JUCE_VST_Project.zip`;
      document.body.appendChild(a);
      a.click();
      document.body.removeChild(a);
      URL.revokeObjectURL(url);
      
      setLog("JUCE BUNDLER: Downloaded full 'BeatFlow_JUCE_VST_Project.zip' containing operational C++ and CMake elements.");
    } catch (e) {
      console.error(e);
      setLog("JUCE ERROR: Failed to compress project folders client-side.");
    } finally {
      setZipping(false);
    }
  };

  const handleAudioUpload = async (trackId: DrumInstrument, file: File) => {
    try {
      if (!file.type.startsWith('audio/') && !file.name.endsWith('.wav') && !file.name.endsWith('.mp3')) {
        setLog("UPLOAD ERROR: Uploaded file must be a valid audio sample format.");
        return;
      }
      setLog(`UPLOADER: Decoding sample file '${file.name}' via Web Audio buffer context...`);
      const arrayBuffer = await file.arrayBuffer();
      const ctx = audioEngine.getContext();
      ctx.decodeAudioData(arrayBuffer, (decodedBuffer) => {
        audioEngine.setCustomBuffer(trackId, decodedBuffer, file.name);
        setCustomSampleNames(prev => ({ ...prev, [trackId]: file.name }));
        setLog(`SAMPLE LOADED: '${file.name}' mapped to instrument ${trackId} slots successfully.`);
      }, (err) => {
        console.error(err);
        setLog(`UPLOAD ERROR: Failed decode arrayBuffer into standard PCM channels.`);
      });
    } catch (err) {
      console.error(err);
      setLog(`UPLOAD ERROR: General exception reading uploaded track sample.`);
    }
  };

  const handleClearUpload = (trackId: DrumInstrument) => {
    audioEngine.clearCustomBuffer(trackId);
    setCustomSampleNames(prev => ({ ...prev, [trackId]: null }));
    setLog(`SAMPLE RESET: Reverted instrument ${trackId} slots back to synthesized physical DSP models.`);
  };

  const handleBounceWav = async () => {
    setBouncing(true);
    setLog("BOUNCER: Initializing faster-than-realtime offline render context at 44.1kHz standard...");
    audioEngine.triggerClick();

    setTimeout(async () => {
      try {
        const renderedBuffer = await audioEngine.renderSequenceOffline(tracks, bpm, groove);
        const wavBlob = bufferToWav(renderedBuffer);
        const audioUrl = URL.createObjectURL(wavBlob);
        const a = document.createElement("a");
        a.href = audioUrl;
        a.download = `BeatFlow_Loop_${bpm}BPM_32steps.wav`;
        document.body.appendChild(a);
        a.click();
        document.body.removeChild(a);
        URL.revokeObjectURL(audioUrl);
        setLog("BOUNCER SUCCESS: High fidelity 32-step stereo WAV loop rendered and downloaded as an audio clip.");
      } catch (e) {
        console.error(e);
        setLog("BOUNCER ERROR: Failed to render full 2-bar stereo loop offline.");
      } finally {
        setBouncing(false);
      }
    }, 100);
  };

  const handleSelectGenre = (selected: GenreProfile) => {
    setGenre(selected);
    loadPresetPattern(selected);
    setIsGenreDropdownOpen(false);
    audioEngine.triggerClick();
  };

  const toggleMute = (trackId: DrumInstrument) => {
    audioEngine.triggerClick();
    setTracks(prev => prev.map(t => t.id === trackId ? { ...t, mute: !t.mute } : t));
  };

  const toggleSolo = (trackId: DrumInstrument) => {
    audioEngine.triggerClick();
    setTracks(prev => prev.map(t => t.id === trackId ? { ...t, solo: !t.solo } : t));
  };

  const handleResetPattern = () => {
    audioEngine.triggerClick();
    setTracks(prev => prev.map(t => ({
      ...t,
      steps: t.steps.map(() => ({ active: false, velocity: 0.7 }))
    })));
    setLog("CONSOLE: Clear matrices completed. Empty sequence ready.");
  };

  return (
    <main 
      className="min-h-screen py-10 px-4 md:px-8 flex flex-col items-center justify-center relative font-mono select-none overflow-x-hidden"
      style={{ backgroundColor: '#232426' }} // Sleek black/warm metallic Ableton workspace backdrop
    >
      
      {/* Background visual detail representing DAW host tracks */}
      <div className="absolute inset-0 opacity-[0.035] pointer-events-none" style={{ backgroundImage: 'repeating-linear-gradient(#fff 0px, #fff 1px, transparent 1px, transparent 40px)' }} />

      {/* Floating VST Wrapper mimicking Ableton Live physical window */}
      <div 
        id="beatflow-vst-window"
        className={`w-full ${showJuceVisualizer ? 'max-w-[1440px]' : 'max-w-[960px]'} bg-[#1a1b1f] rounded-xl border border-[#3e4147] shadow-[0_25px_50px_-12px_rgba(0,0,0,0.85)] p-6 z-10 transition-all duration-300 relative`}
      >
        
        {/* VST Top Title / Menu Control Bar */}
        <header className="flex flex-col sm:flex-row justify-between items-start sm:items-center border-b border-[#2d2e33] pb-4 mb-5 gap-3">
          
          {/* Logo brand */}
          <div className="flex items-center gap-3">
            <div className="w-5 h-5 rounded-full bg-gradient-to-tr from-[#FF3333] to-[#FFAA22] animate-pulse flex items-center justify-center shadow-[0_0_8px_rgba(255,51,51,0.6)]">
              <span className="w-2 h-2 rounded-full bg-white opacity-90" />
            </div>
            <div>
              <h1 className="headline-lg text-[#efefef] tracking-wider uppercase inline-block font-bold">
                BEAT<span className="opacity-60 text-white font-light">FLOW</span>
              </h1>
              <p className="text-[10px] text-[#84878d] mt-0.5 tracking-widest body-md">VIRTUAL HARDWARE STEP-SEQUENCER</p>
            </div>
          </div>

          {/* Interactive Preset selector and sync details matching the design */}
          <div className="flex items-center gap-2 flex-wrap w-full sm:w-auto">
            
            {/* JUCE Workbench Toggler */}
            <button
              onClick={() => { setShowJuceVisualizer(!showJuceVisualizer); audioEngine.triggerClick(); }}
              className={`h-[36px] px-3.5 rounded-md border text-[9px] font-extrabold tracking-widest uppercase flex items-center gap-2 transition-all cursor-pointer ${showJuceVisualizer ? 'bg-amber-950/40 text-[#FFAA22] border-amber-800' : 'bg-[#24262b] text-[#8c9199] border-[#3e4147] hover:text-white hover:bg-[#2d3036]'}`}
            >
              <Code2 className="w-3.5 h-3.5" />
              JUCE C++ WORKSPACE {showJuceVisualizer ? 'ON' : 'OFF'}
            </button>

            {/* Genre Preset Selector Dropdown */}
            <div className="relative">
              <button
                onClick={() => { setIsGenreDropdownOpen(!isGenreDropdownOpen); audioEngine.triggerClick(); }}
                className="bg-[#24262b] hover:bg-[#2d3036] active:bg-[#1a1b1f] text-white border border-[#3c3e44] text-[11px] font-medium tracking-wide uppercase px-4 h-[36px] rounded-md flex items-center justify-between gap-3 shadow-[0_2px_4px_rgba(0,0,0,0.3)] min-w-[160px] cursor-pointer"
              >
                <div className="flex items-center gap-2">
                  <Music className="w-3.5 h-3.5 text-[#FF3333]" />
                  <span className="text-[11px] font-bold label-md text-[#FFAA22]">{genre}</span>
                </div>
                <ChevronDown className="w-4 h-4 opacity-50" />
              </button>

              {/* Dropdown Options overlay */}
              {isGenreDropdownOpen && (
                <div className="absolute top-[40px] left-0 w-full bg-[#1b1c20] border border-[#3e4147] rounded-md shadow-2xl z-30 py-1 overflow-hidden font-bold">
                  {(Object.keys(BEAT_PRESETS) as GenreProfile[]).map((prestKey) => (
                    <button
                      key={prestKey}
                      onClick={() => handleSelectGenre(prestKey)}
                      className={`w-full text-left px-4 py-2 hover:bg-[#FF3333]/15 text-[11px] font-bold tracking-wider uppercase transition-colors block cursor-pointer ${genre === prestKey ? 'text-[#FF3333] bg-[#24262b]' : 'text-[#8c9199]'}`}
                    >
                      {prestKey}
                    </button>
                  ))}
                </div>
              )}
            </div>

            {/* Simulated Cloud Sync status */}
            <button
              onClick={() => { setIsCloudSynced(!isCloudSynced); audioEngine.triggerClick(); }}
              className={`h-[36px] px-3.5 rounded-md border text-[9px] font-bold tracking-widest uppercase flex items-center gap-2 transition-all cursor-pointer ${isCloudSynced ? 'bg-[#15251f] text-[#3dd197] border-[#1d4536]' : 'bg-[#291717] text-[#f45353] border-[#592626]'}`}
            >
              <Cloud className={`w-3.5 h-3.5 ${isCloudSynced && 'animate-bounce'}`} />
              {isCloudSynced ? 'CLOUD SYNC\'D' : 'LOCAL CACHE'}
            </button>
          </div>

        </header>

        {/* Dynamic Multi-Column Workbench Split */}
        <div className={`flex flex-col ${showJuceVisualizer ? 'lg:flex-row' : ''} gap-6 mt-1`}>
          
          {/* LEFT CHANNEL: Interactive Canvas Workspace */}
          <div className="flex-1 min-w-0">

        {/* Floating Player Transport Control HUD (Play, Pause, Volume, BPM) */}
        <section className="bg-[#24262b] border border-[#323338] rounded-lg p-3.5 mb-6 flex flex-wrap justify-between items-center gap-4 shadow-inner">
          <div className="flex items-center gap-2">
            
            {/* Play trigger button */}
            <button
              onClick={() => { setIsPlaying(!isPlaying); audioEngine.triggerClick(); }}
              className={`w-11 h-11 rounded-md flex items-center justify-center gap-1.5 font-bold transition-all border shadow-md cursor-pointer ${isPlaying ? 'bg-[#f45353] text-[#111] border-red-400 font-extrabold' : 'bg-[#e2e8f0] hover:bg-white text-stone-900 border-stone-300'}`}
              title={isPlaying ? 'Stop loop' : 'Play sequence'}
            >
              {isPlaying ? <Square className="w-5 h-5 fill-current" /> : <Play className="w-5 h-5 fill-current ml-0.5" />}
            </button>

            {/* Clear button */}
            <button
              onClick={handleResetPattern}
              className="px-3 h-11 bg-[#1a1b1f] hover:bg-[#2d3036] active:translate-y-[1px] text-stone-400 hover:text-white rounded-md border border-[#3c3e44] transition-all text-[11px] font-bold tracking-widest uppercase flex items-center gap-1 cursor-pointer"
            >
              <RefreshCw className="w-3.5 h-3.5" />
              Reset Grid
            </button>
          </div>

          {/* Speed Pitch BPM Slider controls */}
          <div className="flex items-center gap-4 flex-1 max-w-[340px]">
            <div className="flex flex-col gap-1 w-full">
              <div className="flex justify-between text-[11px] font-bold text-[#8c9199]">
                <span>TEMPO RATE</span>
                <span className="text-white bg-[#1a1b1f] px-1.5 py-0.5 rounded text-[10px] tracking-normal font-mono font-bold leading-3">{bpm} BPM</span>
              </div>
              <input
                type="range"
                min="60"
                max="180"
                value={bpm}
                onChange={(e) => setBpm(Number(e.target.value))}
                className="w-full h-1 bg-[#1a1b1f] rounded-lg appearance-none cursor-pointer accent-[#FF3333] focus:outline-none"
              />
            </div>
          </div>

          {/* Master Auditory Resonator Gain slider */}
          <div className="flex items-center gap-3 w-full sm:w-[180px]">
            <Volume2 className="w-4 h-4 text-[#8c9199] flex-shrink-0" />
            <div className="flex-1">
              <div className="flex justify-between text-[9px] font-bold text-[#8c9199] mb-1">
                <span>GAIN LEVEL</span>
                <span>{Math.round(volume * 100)}%</span>
              </div>
              <input
                type="range"
                min="0"
                max="1.0"
                step="0.01"
                value={volume}
                onChange={(e) => setVolume(Number(e.target.value))}
                className="w-full h-1 bg-[#1a1b1f] rounded-lg appearance-none cursor-pointer accent-[#FF3333]"
              />
            </div>
          </div>

        </section>

        {/* 32 STEP SEQUENCER MATRIX DISPLAY */}
        <section className="bg-[#151619] border border-[#2d2e33] rounded-lg p-5 mb-6 overflow-x-auto">
          
          {/* 32 STEP SEQUENCER CONTROL & PAGINATION HEADER */}
          <div className="flex flex-wrap items-center justify-between gap-3 mb-4 border-b border-[#2d2e33]/50 pb-4 min-w-[620px]">
            <div className="flex items-center gap-3">
              <span className="text-[11px] font-bold text-[#8c9199] tracking-wider uppercase">32-STEP SEQUENCER TIMELINE</span>
              
              {/* Page selectors */}
              <div className="flex bg-[#1a1b1f] p-0.5 rounded-md border border-[#2d2e33]">
                <button
                  type="button"
                  onClick={() => {
                    audioEngine.triggerClick();
                    setActivePage('A');
                    setAutoScroll(false); // Disable autoScroll on manual page switch
                  }}
                  className={`px-3 py-1 text-[9px] font-bold tracking-widest rounded-sm transition-all uppercase cursor-pointer ${
                    activePage === 'A'
                      ? 'bg-[#FF3333] text-white shadow-md'
                      : 'text-[#8c9199] hover:text-white'
                  }`}
                >
                  Page A (1-16)
                </button>
                <button
                  type="button"
                  onClick={() => {
                    audioEngine.triggerClick();
                    setActivePage('B');
                    setAutoScroll(false); // Disable autoScroll on manual page switch
                  }}
                  className={`px-3 py-1 text-[9px] font-bold tracking-widest rounded-sm transition-all uppercase cursor-pointer ${
                    activePage === 'B'
                      ? 'bg-[#FF3333] text-white shadow-md'
                      : 'text-[#8c9199] hover:text-white'
                  }`}
                >
                  Page B (17-32)
                </button>
              </div>

              {/* Follow playhead toggle */}
              <button
                type="button"
                onClick={() => {
                  audioEngine.triggerClick();
                  setAutoScroll(!autoScroll);
                }}
                className={`flex items-center gap-1.5 px-2.5 py-1 text-[9px] font-extrabold tracking-widest border rounded transition-colors uppercase cursor-pointer ${
                  autoScroll 
                    ? 'text-[#76D2B6] border-[#1d4536] bg-[#15251f]' 
                    : 'text-stone-500 border-stone-800 hover:text-stone-300'
                }`}
                title="Automatically scroll focus page with playhead timeline"
              >
                <div className={`w-1.5 h-1.5 rounded-full ${autoScroll ? 'bg-[#76D2B6] animate-pulse shadow-[0_0_4px_#76D2B6]' : 'bg-stone-500'}`} />
                FOLLOW PLAYHEAD
              </button>
            </div>

            {/* Render loop WAV export action */}
            <button
              onClick={handleBounceWav}
              disabled={bouncing}
              className={`h-[30px] px-3 rounded text-[9px] font-extrabold tracking-widest uppercase flex items-center gap-1.5 transition-all cursor-pointer border
                ${bouncing 
                  ? 'bg-red-950 text-red-400 border-red-800 animate-pulse' 
                  : 'bg-[#1e2d2a] hover:bg-[#253a35] text-[#76D2B6] border-[#1d4536] hover:border-[#2d6f57] shadow-sm'
                }
              `}
              title="Render active 32-step sequence to stereo WAV audio file instantly"
            >
              <Download className={`w-3.5 h-3.5 ${bouncing && 'animate-spin'}`} />
              {bouncing ? 'RENDERING LOOP...' : 'BOUNCE WAV LOOP'}
            </button>
          </div>

          {/* Step Timeline Indicator Grid */}
          <div className="flex items-center gap-2 mb-3 min-w-[620px]">
            {/* Header spacer block to align steps */}
            <div className="w-[140px] flex-shrink-0" />
            
            {/* Timeline Steps */}
            <div className="flex-1 grid grid-cols-16 gap-1 px-1">
              {Array(16).fill(null).map((_, idx) => {
                const targetStepIdx = idx + (activePage === 'B' ? 16 : 0);
                const stepNum = targetStepIdx + 1;
                // Highlight standard markers specified in the image screenshot (4, 8, 10, 12, 14, 16, 20, 24, 26, 28, 30, 32)
                const isHighlight = [4, 8, 10, 12, 14, 16, 20, 24, 26, 28, 30, 32].includes(stepNum);
                const isCurrentPlaying = targetStepIdx === activeStep;

                return (
                  <div 
                    key={idx}
                    className="flex flex-col items-center justify-center"
                  >
                    <span 
                      className={`text-[9px] font-bold tracking-normal transition-colors duration-150 ${isCurrentPlaying ? 'text-[#FF3333]' : isHighlight ? 'text-[#efefef]' : 'text-[#44464c]'}`}
                    >
                      {stepNum}
                    </span>
                    <div 
                      className={`w-1.5 h-1.5 rounded-full mt-1.5 transition-all duration-100 ${isCurrentPlaying ? 'bg-[#FF3333] shadow-[0_0_6px_rgba(255,51,51,0.9)]' : 'bg-transparent'}`} 
                    />
                  </div>
                );
              })}
            </div>
          </div>

          {/* Tracks layout rows */}
          <div className="flex flex-col gap-2 min-w-[620px]">
            {tracks.map((track) => {
              return (
                <div 
                  key={track.id}
                  className="flex items-center gap-2 animate-fade-in"
                >
                  
                  {/* Left Label module with Waveform Line & drag-drop upload zone */}
                  <div 
                    className={`w-[140px] h-[72px] flex-shrink-0 rounded-md p-2 flex flex-col justify-between relative overflow-hidden border transition-all duration-200 group
                      ${draggedOverTrack === track.id 
                        ? 'bg-[#182823] border-[#76D2B6] scale-[1.02]' 
                        : 'bg-[#24262b] border-[#323338] hover:border-[#42444c]'
                      }
                    `}
                    onDragOver={(e) => {
                      e.preventDefault();
                      setDraggedOverTrack(track.id);
                    }}
                    onDragLeave={() => {
                      setDraggedOverTrack(null);
                    }}
                    onDrop={(e) => {
                      e.preventDefault();
                      setDraggedOverTrack(null);
                      const file = e.dataTransfer.files[0];
                      if (file) {
                        handleAudioUpload(track.id, file);
                      }
                    }}
                  >
                    {/* Hidden Native File Input */}
                    <input 
                      type="file"
                      accept="audio/*"
                      className="hidden"
                      ref={(el) => { fileInputRefs.current[track.id] = el; }}
                      onChange={(e) => {
                        const file = e.target.files?.[0];
                        if (file) {
                          handleAudioUpload(track.id, file);
                        }
                      }}
                    />

                    <div className="flex justify-between items-start z-10 w-full">
                      <div className="flex flex-col gap-0.5 max-w-[85px]">
                        <span className="text-[10px] font-extrabold text-white tracking-wider uppercase truncate block">
                          {track.name}
                        </span>
                        {customSampleNames[track.id] ? (
                          <span 
                            className="text-[8px] font-mono text-[#76D2B6] truncate block max-w-[70px] font-bold"
                            title={customSampleNames[track.id] || ''}
                          >
                            {customSampleNames[track.id]}
                          </span>
                        ) : (
                          <span className="text-[8px] font-mono text-stone-500 font-medium">
                            PHYSICAL SYNTH
                          </span>
                        )}
                      </div>
                      <div className="flex gap-1 z-10 select-none">
                        {/* Mute button indicator */}
                        <button
                          onClick={() => toggleMute(track.id)}
                          className={`w-4 h-4 rounded text-[8px] font-extrabold flex items-center justify-center cursor-pointer transition-colors border ${track.mute ? 'bg-red-950 text-red-100 border-red-800' : 'bg-[#1a1b1f] text-stone-500 border-stone-800 hover:text-white'}`}
                        >
                          M
                        </button>
                        {/* Solo button indicator */}
                        <button
                          onClick={() => toggleSolo(track.id)}
                          className={`w-4 h-4 rounded text-[8px] font-extrabold flex items-center justify-center cursor-pointer transition-colors border ${track.solo ? 'bg-amber-950 text-amber-100 border-amber-800 font-extrabold' : 'bg-[#1a1b1f] text-stone-500 border-stone-800 hover:text-white'}`}
                        >
                          S
                        </button>
                      </div>
                    </div>

                    {/* Lower Zone for loads/clears, and custom wave miniature canvas */}
                    <div className="flex items-center justify-between mt-0.5 z-10 w-full select-none">
                      {customSampleNames[track.id] ? (
                        <button
                          onClick={(e) => {
                            e.stopPropagation();
                            handleClearUpload(track.id);
                          }}
                          className="text-[9px] font-bold text-red-400 hover:text-red-300 transition-colors flex items-center gap-0.5 cursor-pointer leading-tight"
                          title="Revert to Synth Engine DSP"
                        >
                          <svg xmlns="http://www.w3.org/2000/svg" fill="none" viewBox="0 0 24 24" strokeWidth={2.5} stroke="currentColor" className="w-2.5 h-2.5">
                            <path strokeLinecap="round" strokeLinejoin="round" d="M14.74 9l-.346 9m-4.788 0L9.26 9m9.968-3.21c.342.052.682.107 1.022.166m-1.022-.165L18.16 19.673a2.25 2.25 0 01-2.244 2.077H8.084a2.25 2.25 0 01-2.244-2.077L4.772 5.79m14.456 0a48.108 48.108 0 00-3.478-.397m-12 .562c.34-.059.68-.114 1.022-.165m0 0a48.11 48.11 0 013.478-.397m7.5 0v-.916c0-1.18-.91-2.164-2.09-2.201a51.964 51.964 0 00-3.32 0c-1.18.037-2.09 1.022-2.09 2.201v.916m7.5 0a48.667 48.667 0 00-7.5 0" />
                          </svg>
                          CLEAR
                        </button>
                      ) : (
                        <button
                          onClick={() => {
                            fileInputRefs.current[track.id]?.click();
                          }}
                          className="text-[9px] font-bold text-[#76D2B6] hover:text-[#a0ffdf] transition-colors flex items-center gap-0.5 cursor-pointer leading-tight"
                          title="Upload custom WAV/MP3 sample"
                        >
                          <svg xmlns="http://www.w3.org/2000/svg" fill="none" viewBox="0 0 24 24" strokeWidth={2.5} stroke="currentColor" className="w-2.5 h-2.5">
                            <path strokeLinecap="round" strokeLinejoin="round" d="M3 16.5v2.25A2.25 2.25 0 005.25 21h13.5A2.25 2.25 0 0021 18.75V16.5m-13.5-9L12 3m0 0l4.5 4.5M12 3v13.5" />
                          </svg>
                          UPLOAD
                        </button>
                      )}
                      
                      {/* Mini wave indicators in corner */}
                      <div className="flex gap-[1.5px] h-2.5 items-end self-end opacity-75">
                        {Array(5).fill(null).map((_, i) => (
                          <div 
                            key={i} 
                            className="w-[1.5px] rounded-sm transition-all duration-300"
                            style={{ 
                              height: `${2 + Math.abs(Math.sin(i * 1.5 + (isPlaying ? activeStep : 0))) * 6}px`,
                              backgroundColor: customSampleNames[track.id] ? '#76D2B6' : track.colorAccent 
                            }} 
                          />
                        ))}
                      </div>
                    </div>
                  </div>
 
                  {/* Sliced Oblong Step Triggers Grid view for current page focal index */}
                  <div className="flex-1 grid grid-cols-16 gap-1 px-1">
                    {track.steps.slice(activePage === 'B' ? 16 : 0, activePage === 'B' ? 32 : 16).map((step, localIdx) => {
                      const idx = localIdx + (activePage === 'B' ? 16 : 0);
                      const isCurrentStepPlayed = idx === activeStep;
                      
                      return (
                        <div
                          key={idx}
                          onClick={() => toggleStep(track.id, idx)}
                          title="Click to toggle hit. Scroll while hovering to modulate velocity"
                          onWheel={(e) => {
                            if (step.active) {
                              e.preventDefault();
                              const change = e.deltaY < 0 ? 0.05 : -0.05;
                              adjustVelocity(track.id, idx, step.velocity + change);
                            }
                          }}
                          className={`
                            h-[72px] rounded-md transition-all duration-150 relative cursor-pointer select-none flex flex-col items-center justify-between py-2 border-t border-b border-r border-l
                            ${step.active 
                              ? 'bg-gradient-to-b from-[#3c3e44] to-[#24262b] scale-[0.98]' 
                              : 'bg-gradient-to-b from-[#24262b] to-[#1a1b1f] hover:from-[#2a2d33] hover:to-[#222328]'
                            }
                            ${step.active && isCurrentStepPlayed 
                              ? 'border-white/80 shadow-[0_0_12px_rgba(255,255,255,0.7)]' 
                              : step.active 
                                ? 'border-[#52555c] shadow-[0_3px_5px_rgba(0,0,0,0.5)]' 
                                : 'border-[#323338] hover:border-[#40434a]'
                            }
                          `}
                        >
                          
                          {/* Top lighting row pointer indicator */}
                          <div 
                            className={`w-5 h-1 rounded-sm mt-0.5 transition-all duration-200 ${step.active ? (isCurrentStepPlayed ? 'bg-white shadow-[0_0_8px_white]' : 'bg-[#e2e8f0]') : 'bg-stone-900'}`} 
                          />
 
                          {/* Static central schematic vector hardware icon inside step */}
                          <div className="opacity-95">
                            {track.id === 'KICK' && <KickIcon active={step.active} />}
                            {track.id === 'SNARE' && <SnareIcon active={step.active} />}
                            {track.id === 'HI-HAT' && <HiHatIcon active={step.active} />}
                            {track.id === 'PERC' && <PercIcon active={step.active} />}
                          </div>
 
                          {/* Velocity columns level indicator rendering inside step */}
                          {step.active ? (
                            <div className="w-10/12 h-1 bg-[#1a1b1f] rounded-lg overflow-hidden flex items-center justify-center p-0.5">
                              <div 
                                className="h-full rounded-sm" 
                                style={{ 
                                  width: `${Math.round(step.velocity * 100)}%`, 
                                  backgroundColor: track.colorAccent 
                                }} 
                              />
                            </div>
                          ) : (
                            <div className="h-1" />
                          )}
 
                          {/* Hover sweep overlay */}
                          <div className={`absolute inset-0 rounded-md pointer-events-none opacity-[0.035] ${isCurrentStepPlayed ? 'bg-white' : 'bg-transparent'}`} />
                        </div>
                      );
                    })}
                  </div>

                </div>
              );
            })}
          </div>

        </section>

        {/* BOTTOM METADATA CONTROLS ROW (Complexity, Groove, Exporter grid) */}
        <section className="grid grid-cols-1 md:grid-cols-12 gap-5 items-stretch">
          
          {/* Complexity Slider Block (col-span-4) */}
          <div className="md:col-span-4 bg-[#24262b] border border-[#323338] rounded-lg p-4 flex flex-col justify-between shadow-inner">
            <div className="flex flex-col gap-1 w-full">
              <div className="flex justify-between text-[11px] font-bold text-[#8c9199]">
                <span>COMPLEXITY</span>
                <span>{complexity}%</span>
              </div>
              <input
                type="range"
                min="10"
                max="100"
                value={complexity}
                onChange={(e) => setComplexity(Number(e.target.value))}
                className="w-full h-1.5 bg-[#1a1b1f] rounded-lg appearance-none cursor-pointer accent-[#FF3333] focus:outline-none"
              />
              <span className="text-[9px] text-[#84878d] mt-1 pr-1 font-mono body-md uppercase block leading-3 select-none">
                Procedurally alters pattern note density.
              </span>
            </div>
          </div>

          {/* Groove Micro Timing swing (col-span-4) */}
          <div className="md:col-span-4 bg-[#24262b] border border-[#323338] rounded-lg p-4 flex flex-col justify-between shadow-inner">
            <div className="flex flex-col gap-1 w-full">
              <div className="flex justify-between text-[11px] font-bold text-[#8c9199]">
                <span>GROOVE SHUFFLE</span>
                <span>{groove}%</span>
              </div>
              <input
                type="range"
                min="0"
                max="100"
                value={groove}
                onChange={(e) => setGroove(Number(e.target.value))}
                className="w-full h-1.5 bg-[#1a1b1f] rounded-lg appearance-none cursor-pointer accent-[#FF3333] focus:outline-none"
              />
              <span className="text-[9px] text-[#84878d] mt-1 pr-1 font-mono body-md uppercase block leading-3 select-none">
                Applies swing offset to sixteenth sub-beats.
              </span>
            </div>
          </div>

          {/* Tactile DAW Handle "DRAG OUT TO DAW (MIDI/WAV)" (col-span-4) */}
          <div className="md:col-span-4 flex items-stretch">
            <button
              onClick={handleExportMIDI}
              disabled={exporting}
              className={`
                w-full rounded-lg select-none transition-all duration-150 flex items-center justify-between px-5 h-full relative cursor-pointer
                border border-stone-900/60 font-bold uppercase tracking-wider
                ${exporting 
                  ? 'bg-[#15251f] text-[#3dd197] translate-y-0.5 shadow-inner' 
                  : 'bg-gradient-to-r from-[#e15045] to-[#FF3333] hover:from-[#f45d52] hover:to-[#ff4545] text-white shadow-[0_4px_10px_rgba(255,51,51,0.4)]'
                }
              `}
              style={{
                fontFamily: '"SFMono-Regular", "Courier New", monospace',
                fontSize: '11px',
                letterSpacing: '0.07em'
              }}
            >
              <div className="flex flex-col items-start text-left select-none relative z-10">
                <span className="label-md font-extrabold text-[12px] flex items-center gap-1">
                  <Download className={`w-4 h-4 ${exporting && 'animate-spin'}`} />
                  {exporting ? 'EXPORTING...' : 'DRAG TO DAW'}
                </span>
                <span className="text-[8px] opacity-80 font-normal normal-case body-md tracking-wider mt-[1px]">
                  {exporting ? 'Compiling binary blocks' : '(MIDI/WAV EXPORT)'}
                </span>
              </div>

              {/* Physical metallic slide grip handle styling from the picture on the right side */}
              <div className="w-[18px] h-[36px] bg-[#1a1b1f] rounded-md border border-[#3e4147] flex flex-col gap-0.5 justify-center items-center shadow-lg cursor-grab">
                <div className="w-2.5 h-[1.5px] bg-[#3e4147]" />
                <div className="w-2.5 h-[1.5px] bg-[#3e4147]" />
                <div className="w-2.5 h-[1.5px] bg-[#3e4147]" />
                <div className="w-2.5 h-[1.5px] bg-[#3e4147]" />
              </div>

              {/* Edge shiny highlights */}
              {!exporting && (
                <span className="absolute inset-x-0.5 top-0.5 h-[1.5px] bg-white/20 rounded-t-sm pointer-events-none" />
              )}
            </button>
          </div>

        </section>

        {/* Live system monitoring terminal log ticker */}
        <section className="mt-5 bg-[#141518] rounded-md border border-[#27282d] px-3.5 py-2 flex items-center gap-2.5 select-text">
          <Terminal className="w-3.5 h-3.5 text-[#FFAA22]" />
          <span className="text-[10px] text-[#8c9199] flex-1 line-clamp-1 body-md select-text">
            {log}
          </span>
          <span className="text-[9px] text-stone-600/90 font-bold select-none">[V1.02]</span>
        </section>

          </div> {/* END LEFT CHANNEL */}

          {/* RIGHT CHANNEL: JUCE C++ VST Workbench panel */}
          {showJuceVisualizer && (
            <div className="w-full lg:w-[480px] xl:w-[500px] flex-shrink-0 bg-[#16171a] rounded-lg border border-[#3e4147] p-4 flex flex-col justify-between shadow-2xl relative">
              
              {/* Highlight ribbon accent line */}
              <span className="absolute inset-x-0 top-0 h-[3px] bg-gradient-to-r from-amber-500 to-[#FF3333] rounded-t-lg pointer-events-none" />

              <div>
                {/* Workbench branding info */}
                <div className="flex justify-between items-center mb-4 mt-1">
                  <div className="flex items-center gap-2">
                    <Code2 className="w-4 h-4 text-[#FFAA22]" />
                    <span className="text-[11px] font-extrabold tracking-widest text-[#efefef] uppercase">JUCE COMPILER PORT</span>
                  </div>
                  <div className="flex items-center gap-2.5">
                    <div className="flex items-center gap-1 bg-[#1c4536]/20 border border-[#1d4536] text-[#3dd197] px-2 py-0.5 rounded text-[8px] font-mono font-bold uppercase tracking-wider select-none">
                      <Sparkles className="w-2.5 h-2.5 animate-spin-slow" /> ACTIVE SYNC
                    </div>
                    {/* Compact Dismiss X button for immediate workspace collapse */}
                    <button
                      onClick={() => { setShowJuceVisualizer(false); audioEngine.triggerClick(); }}
                      className="w-5 h-5 flex items-center justify-center text-[#8c9199] hover:text-white bg-[#1a1b1f] hover:bg-[#2d3036] border border-[#2d2e33] hover:border-[#4e5158] rounded transition-all cursor-pointer"
                      title="Collapse JUCE Workspace"
                    >
                      <X className="w-3 h-3" />
                    </button>
                  </div>
                </div>

                {/* File explorer folders hierarchy */}
                <div className="bg-[#0f1012] border border-[#2c2e33] rounded p-2.5 mb-3">
                  <div className="flex items-center gap-1.5 text-[#8c9199] text-[9px] font-bold uppercase tracking-wider mb-2 select-none">
                    <FolderOpen className="w-3 h-3 text-[#FFAA22]" />
                    <span>Workspace File Tree</span>
                  </div>
                  
                  {/* File Lists options */}
                  <div className="flex flex-col gap-1">
                    {/* CMakeLists File selector block */}
                    <button
                      onClick={() => { setSelectedJuceFile('CMakeLists.txt'); audioEngine.triggerClick(); }}
                      className={`flex items-center justify-between px-2.5 py-1.5 rounded transition-all cursor-pointer text-[10px] text-left font-mono ${selectedJuceFile === 'CMakeLists.txt' ? 'bg-[#FF3333]/15 text-[#FF3333] border-l-2 border-[#FF3333]' : 'bg-transparent text-stone-400 hover:bg-[#202126] hover:text-white'}`}
                    >
                      <span className="flex items-center gap-1.5 font-bold">⚙️ CMakeLists.txt</span>
                      <span className="text-[8px] opacity-50 font-mono">BUILD HEADER</span>
                    </button>

                    {/* Source directory spacer indicator */}
                    <div className="text-[8.5px] text-stone-600 font-bold px-1.5 uppercase tracking-widest mt-1 mb-0.5 select-none font-mono">📂 Source /</div>

                    {/* Source files tabs */}
                    {['SynthEngine.h', 'PluginProcessor.h', 'PluginProcessor.cpp', 'PluginEditor.h', 'PluginEditor.cpp', 'BeatFlowLookAndFeel.h'].map((fileName) => (
                      <button
                        key={fileName}
                        onClick={() => { setSelectedJuceFile(fileName); audioEngine.triggerClick(); }}
                        className={`flex items-center justify-between ml-3 px-2.5 py-1 rounded transition-all cursor-pointer text-[10px] text-left font-mono ${selectedJuceFile === fileName ? 'bg-amber-500/10 text-[#FFAA22] border-l-2 border-[#FFAA22]' : 'bg-transparent text-stone-400 hover:bg-[#202126] hover:text-white'}`}
                      >
                        <span className="flex items-center gap-1.5 font-bold">
                          <FileCode className="w-3 h-3 opacity-60" />
                          {fileName}
                        </span>
                        <span className="text-[8px] opacity-40 font-mono uppercase">
                          {fileName === 'BeatFlowLookAndFeel.h' ? 'LOOK & FEEL' : (fileName.endsWith('.h') ? 'HEADER' : 'C++ SRC')}
                        </span>
                      </button>
                    ))}
                  </div>
                </div>

                {/* Double Core Action panel */}
                <div className="grid grid-cols-2 gap-2 mb-3">
                  {/* Save Zip button */}
                  <button
                    onClick={handleDownloadJuceZip}
                    disabled={zipping}
                    className="w-full h-9 bg-gradient-to-r from-amber-500 to-[#FFAA22] text-stone-900 border border-stone-800 hover:brightness-110 active:brightness-95 select-none transition-all duration-100 flex items-center justify-center gap-1.5 rounded text-[9px] font-extrabold tracking-widest uppercase cursor-pointer"
                  >
                    <Download className={`w-3.5 h-3.5 ${zipping && 'animate-bounce'}`} />
                    {zipping ? 'ZIPPING...' : 'DOWNLOAD C++ ZIP'}
                  </button>

                  {/* Copy current file to clipboard */}
                  <button
                    onClick={handleCopyCode}
                    className="w-full h-9 bg-[#24262b] text-white border border-[#3e4147] hover:bg-[#2e3137] select-none transition-all duration-100 flex items-center justify-center gap-1.5 rounded text-[9px] font-bold tracking-widest uppercase cursor-pointer"
                  >
                    {copied ? <Check className="w-3.5 h-3.5 text-[#3dd197]" /> : <Copy className="w-3.5 h-3.5 text-stone-400" />}
                    {copied ? 'COPIED BUFFER' : 'COPY CPP CODE'}
                  </button>
                </div>

                {/* Scrollable Syntactic Code viewport */}
                <div className="relative rounded border border-[#2e3137] overflow-hidden bg-[#0a0b0d]">
                  
                  {/* Mini floating name indicator */}
                  <div className="bg-[#111215] border-b border-[#23252a] px-3 py-1.5 flex justify-between items-center text-[8.5px] text-[#8c9199] font-mono uppercase tracking-wider select-none">
                    <span>Active File: source/{selectedJuceFile}</span>
                    <span className="text-[#FFAA22] font-bold">JUCE CLOCK ACTIVE &bull; synced</span>
                  </div>

                  {/* Preloaded high density syntax view frame */}
                  <pre 
                    className="overflow-auto max-h-[290px] p-3 text-stone-300 font-mono text-[10.5px] whitespace-pre select-text text-left select-text scrollbar-thin scrollbar-thumb-stone-800"
                    dangerouslySetInnerHTML={{
                      __html: (() => {
                        const rawCode = getSelectedCodeContent();
                        // Lightweight elegant highlighting replacement
                        let escaped = rawCode
                          .replace(/&/g, '&amp;')
                          .replace(/</g, '&lt;')
                          .replace(/>/g, '&gt;');
                        
                        // Comments: // ... or /* ... */
                        escaped = escaped.replace(/(\/\/.*)/g, '<span class="text-stone-500 font-light font-mono">$1</span>');
                        
                        // Directives: #include, #pragma, etc.
                        escaped = escaped.replace(/(#include\s+&lt;.*&gt;)/g, '<span class="text-rose-400 font-bold font-mono">$1</span>');
                        escaped = escaped.replace(/(#include\s+".*")/g, '<span class="text-rose-400 font-bold font-mono">$1</span>');
                        escaped = escaped.replace(/(#pragma\s+\w+)/g, '<span class="text-rose-400 font-bold font-mono">$1</span>');
                        escaped = escaped.replace(/(#ifndef\s+\w+|#define\s+\w+|#endif)/g, '<span class="text-rose-400 font-bold font-mono">$1</span>');

                        // Standard C++ primitives
                        const primitives = /\b(void|int|double|float|bool|char|virtual|override|const|class|public|private|protected|nullptr)\b/g;
                        escaped = escaped.replace(primitives, '<span class="text-[#FFAA22] font-semibold font-mono">$1</span>');

                        // Standard C++ headers/types
                        const stdTypes = /\b(std|std::random_device|std::mt19937|std::uniform_real_distribution|std::tanh|std::exp|std::sin|std::floor|juce|include|find_package|target_sources|target_link_libraries|juce_add_plugin)\b/g;
                        escaped = escaped.replace(stdTypes, '<span class="text-[#76D2B6] font-bold font-mono">$1</span>');

                        // Strings
                        escaped = escaped.replace(/("[^"]*")/g, '<span class="text-emerald-400 font-mono">$1</span>');

                        return escaped;
                      })()
                    }}
                  />
                </div>

              </div>

              {/* Dynamic Host Diagnostics Console block */}
              <div className="mt-4 bg-[#0a0b0d] border border-[#2b2d32] p-2.5 rounded font-mono text-[9px] select-text">
                <div className="flex gap-1.5 items-center text-[#3dd197] font-semibold tracking-wider uppercase mb-1">
                  <span className="w-1.5 h-1.5 bg-[#3dd197] rounded-full animate-ping" />
                  <span>DSPDYNAMICS VALIDATOR v1.0.3</span>
                </div>
                <div className="text-stone-400 leading-relaxed font-mono">
                  &bull; <span className="text-white">CMake Target:</span> BeatFlowVST &rArr; Standalone, VST3, AU<br />
                  &bull; <span className="text-white">Sample Rate:</span> 44.1kHz sample-accurate floating phase<br />
                  &bull; <span className="text-white">Embedded array status:</span> Synced with {tracks.reduce((acc, t) => acc + t.steps.filter(s => s.active).length, 0)} active sound triggers!
                </div>
              </div>

            </div>
          )}

        </div> {/* END WORKSPACE MULTI-COLUMN SPLIT */}

      </div>

      {/* Elegant informative guidelines in page margin conforming to constraints */}
      <footer className="mt-8 text-center text-[10px] text-stone-500/80 tracking-widest leading-relaxed uppercase select-none">
        <p>Interactive SFMono VST workspace &bull; Scroll hovered steps to modulate midi velocities</p>
        <p className="mt-1">Designed with genuine Web Audio synthesis &bull; Output tracks align properly in standard tracks</p>
      </footer>

    </main>
  );
}
