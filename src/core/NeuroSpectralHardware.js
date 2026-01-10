// Path: src/core/NeuroSpectralHardware.js

import crypto from 'crypto';

export class NeuroSpectralHardware {
  // ...existing code...

  /**
   * Compute a simple energy envelope for a virtual object.
   * This does NOT mint; it only derives bounded AU.ET/CSP demand
   * that an external ALN ledger can satisfy or reject.
   */
  _attachEnergyEnvelope(virtualObject) {
    const baseDemand = (() => {
      switch (virtualObject.category) {
        case 'neuro-intent':
          return { auetFast: 12n, auetSlow: 4n, csp: 3n };
        case 'network-latency':
          return { auetFast: 8n, auetSlow: 2n, csp: 2n };
        case 'sensory-capacity':
          return { auetFast: 16n, auetSlow: 6n, csp: 4n };
        case 'cognitive-state':
          return { auetFast: 10n, auetSlow: 3n, csp: 3n };
        default:
          return { auetFast: 4n, auetSlow: 1n, csp: 1n };
      }
    })();

    // Clamp multipliers into [0,1] using existing fields
    const m =
      typeof virtualObject.fields === 'object'
        ? Object.values(virtualObject.fields)
            .filter((v) => typeof v === 'number' && Number.isFinite(v))
            .reduce((acc, v) => acc + Math.max(0, Math.min(1, v)), 0) /
          Math.max(
            1,
            Object.values(virtualObject.fields).filter(
              (v) => typeof v === 'number' && Number.isFinite(v),
            ).length,
          )
        : 0.5;

    const scale = BigInt(Math.floor(1 + m * 4)); // 1..5

    return {
      ...virtualObject,
      energyEnvelope: {
        auetFastRequested: baseDemand.auetFast * scale,
        auetSlowRequested: baseDemand.auetSlow * scale,
        cspRequested: baseDemand.csp * scale,
        // placeholders for ledger responses
        auetFastGranted: 0n,
        auetSlowGranted: 0n,
        cspGranted: 0n,
      },
    };
  }
}
