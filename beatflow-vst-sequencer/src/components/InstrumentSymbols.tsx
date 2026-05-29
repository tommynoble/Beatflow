/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

import React from 'react';

// Decals rendered inside each oblong step button corresponding to physical hardware:

export const KickIcon: React.FC<{ active: boolean }> = ({ active }) => (
  <svg 
    viewBox="0 0 24 24" 
    className={`w-6 h-6 transition-all duration-300 ${active ? 'text-white drop-shadow-[0_0_6px_rgba(255,255,255,0.9)] opacity-100' : 'text-[#888c94] opacity-40'}`}
    fill="none" 
    stroke="currentColor" 
    strokeWidth="1.5"
    strokeLinecap="round" 
    strokeLinejoin="round"
  >
    {/* Angled kick drum barrel as shown to match physical hardware silhouette */}
    <ellipse cx="12" cy="12" rx="6" ry="8" transform="rotate(-15 12 12)" />
    <path d="M7 6l-2-2M17 18l2 2M5 16l-1 2M19 8l1-2" />
    <path d="M10 12h4M12 9v6" strokeWidth="1.0" opacity="0.6" />
    <circle cx="12" cy="12" r="1.5" fill="currentColor" opacity="0.8" />
  </svg>
);

export const SnareIcon: React.FC<{ active: boolean }> = ({ active }) => (
  <svg 
    viewBox="0 0 24 24" 
    className={`w-6 h-6 transition-all duration-300 ${active ? 'text-white drop-shadow-[0_0_6px_rgba(255,255,255,0.9)] opacity-100' : 'text-[#888c94] opacity-40'}`}
    fill="none" 
    stroke="currentColor" 
    strokeWidth="1.5"
    strokeLinecap="round" 
    strokeLinejoin="round"
  >
    {/* Snare cylinder drum + crossed sticks overlay */}
    <rect x="5" y="8" width="14" height="6" rx="1.5" />
    <path d="M5 11h14" strokeWidth="1.0" strokeDasharray="2 1" />
    <path d="M3 17l6-6M21 17l-6-6" strokeWidth="1.2" strokeLinecap="round" />
  </svg>
);

export const HiHatIcon: React.FC<{ active: boolean }> = ({ active }) => (
  <svg 
    viewBox="0 0 24 24" 
    className={`w-6 h-6 transition-all duration-300 ${active ? 'text-white drop-shadow-[0_0_6px_rgba(255,255,255,0.9)] opacity-100' : 'text-[#888c94] opacity-40'}`}
    fill="none" 
    stroke="currentColor" 
    strokeWidth="1.5"
    strokeLinecap="round" 
    strokeLinejoin="round"
  >
    {/* Nested double hi-hat cymbals */}
    <path d="M4 14c0-3 4-5 8-5s8 2 8 5H4z" />
    <path d="M5 15.5c0-1.5 3-2.5 7-2.5s7 1 7 2.5H5z" opacity="0.7" />
    <path d="M12 4v5" />
    <path d="M10 4h4" />
  </svg>
);

export const PercIcon: React.FC<{ active: boolean }> = ({ active }) => (
  <svg 
    viewBox="0 0 24 24" 
    className={`w-6 h-6 transition-all duration-300 ${active ? 'text-white drop-shadow-[0_0_6px_rgba(255,255,255,0.9)] opacity-100' : 'text-[#888c94] opacity-40'}`}
    fill="none" 
    stroke="currentColor" 
    strokeWidth="1.5"
    strokeLinecap="round" 
    strokeLinejoin="round"
  >
    {/* Custom bongo / conga shape decal outline */}
    <path d="M7 6h10" />
    <path d="M8 6l1 12c.1.8.8 1.4 1.6 1.4h2.8c.8 0 1.5-.6 1.6-1.4l1-12" />
    <ellipse cx="12" cy="6" rx="5" ry="1.5" />
    <path d="M8 12h8" strokeWidth="1" strokeDasharray="2 2" />
  </svg>
);
