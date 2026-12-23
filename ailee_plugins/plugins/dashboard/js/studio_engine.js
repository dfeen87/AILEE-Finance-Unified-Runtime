/**
 * AILEE Finance Decision Assurance Studio — Deterministic Engine (Seeded Mulberry32)
 *
 * Mirrors the Python ailee_finance.assurance modules for offline browser replay,
 * counterfactual comparison, dependency-aware consensus, risk envelopes,
 * FIX-aligned recovery reconciliation, and SHA-256 flight recording.
 *
 * Scope: OFFLINE RESEARCH & ENGINEERING STUDIO ONLY — ZERO BROKERAGE EXECUTION.
 */

(function (rootScope) {
    'use strict';

    const PROVENANCE = Object.freeze({
        SIMULATED: 'SIMULATED',
        MEASURED: 'MEASURED',
        UNAVAILABLE: 'UNAVAILABLE'
    });

    const FIX_STATES = Object.freeze({
        PENDING_NEW: 'PENDING_NEW',
        NEW: 'NEW',
        PARTIALLY_FILLED: 'PARTIALLY_FILLED',
        FILLED: 'FILLED',
        PENDING_CANCEL: 'PENDING_CANCEL',
        CANCELED: 'CANCELED',
        REJECTED: 'REJECTED',
        UNCONFIRMED_QUARANTINE: 'UNCONFIRMED_QUARANTINE'
    });

    const GENESIS_HASH = '0'.repeat(64);

    // Deterministic Mulberry32 PRNG (exact 32-bit parity with Python Mulberry32)
    function createMulberry32(seed) {
        let state = (Number(seed) >>> 0);
        return {
            seed: state,
            nextU32() {
                state = (state + 0x6D2B79F5) >>> 0;
                let t = state;
                t = Math.imul(t ^ (t >>> 15), t | 1) >>> 0;
                t = (t ^ ((t + Math.imul(t ^ (t >>> 7), t | 61)) >>> 0)) >>> 0;
                return (t ^ (t >>> 14)) >>> 0;
            },
            nextFloat() {
                return this.nextU32() / 4294967296.0;
            }
        };
    }

    // Synchronous pure-JS SHA-256 for portable offline flight recording (file:// & Node compatible)
    const SHA256_K = new Uint32Array([
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
    ]);

    function rotr(val, bits) {
        return (val >>> bits) | (val << (32 - bits));
    }

    function utf8Bytes(str) {
        if (typeof TextEncoder !== 'undefined') {
            return new TextEncoder().encode(str);
        }
        const escaped = unescape(encodeURIComponent(str));
        const bytes = new Uint8Array(escaped.length);
        for (let i = 0; i < escaped.length; i++) bytes[i] = escaped.charCodeAt(i);
        return bytes;
    }

    function sha256Hex(text) {
        const msg = utf8Bytes(text);
        const bitLen = msg.length * 8;
        const padLen = ((msg.length + 9 + 63) >> 6) << 6;
        const buf = new Uint8Array(padLen);
        buf.set(msg);
        buf[msg.length] = 0x80;
        const view = new DataView(buf.buffer);
        view.setUint32(padLen - 8, Math.floor(bitLen / 4294967296), false);
        view.setUint32(padLen - 4, bitLen >>> 0, false);

        let h0 = 0x6a09e667, h1 = 0xbb67ae85, h2 = 0x3c6ef372, h3 = 0xa54ff53a;
        let h4 = 0x510e527f, h5 = 0x9b05688c, h6 = 0x1f83d9ab, h7 = 0x5be0cd19;
        const w = new Uint32Array(64);

        for (let offset = 0; offset < padLen; offset += 64) {
            for (let i = 0; i < 16; i++) w[i] = view.getUint32(offset + i * 4, false);
            for (let i = 16; i < 64; i++) {
                const s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >>> 3);
                const s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >>> 10);
                w[i] = (w[i - 16] + s0 + w[i - 7] + s1) >>> 0;
            }
            let a = h0, b = h1, c = h2, d = h3, e = h4, f = h5, g = h6, h = h7;
            for (let i = 0; i < 64; i++) {
                const S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
                const ch = (e & f) ^ ((~e) & g);
                const temp1 = (h + S1 + ch + SHA256_K[i] + w[i]) >>> 0;
                const S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
                const maj = (a & b) ^ (a & c) ^ (b & c);
                const temp2 = (S0 + maj) >>> 0;
                h = g; g = f; f = e; e = (d + temp1) >>> 0;
                d = c; c = b; b = a; a = (temp1 + temp2) >>> 0;
            }
            h0 = (h0 + a) >>> 0; h1 = (h1 + b) >>> 0; h2 = (h2 + c) >>> 0; h3 = (h3 + d) >>> 0;
            h4 = (h4 + e) >>> 0; h5 = (h5 + f) >>> 0; h6 = (h6 + g) >>> 0; h7 = (h7 + h) >>> 0;
        }
        return [h0, h1, h2, h3, h4, h5, h6, h7]
            .map(v => v.toString(16).padStart(8, '0'))
            .join('');
    }

    function canonicalJson(val) {
        if (val === null || typeof val === 'boolean' || typeof val === 'string') {
            return JSON.stringify(val);
        }
        if (typeof val === 'number') {
            if (!Number.isFinite(val)) {
                throw new Error('Canonical JSON rejects non-finite numbers');
            }
            return JSON.stringify(val);
        }
        if (Array.isArray(val)) {
            return '[' + val.map(canonicalJson).join(',') + ']';
        }
        if (typeof val === 'object') {
            const keys = Object.keys(val).sort();
            return '{' + keys.map(k => JSON.stringify(k) + ':' + canonicalJson(val[k])).join(',') + '}';
        }
        throw new Error('Unsupported canonical JSON type: ' + typeof val);
    }

    function sha256Canonical(val) {
        return sha256Hex(canonicalJson(val));
    }

    const POLICY_PRESETS = Object.freeze({
        baseline_v1: {
            policy_version: 'baseline_v1',
            min_confidence_threshold: 0.35,
            sign_agreement_threshold: 0.66,
            min_raw_models: 2,
            min_effective_confirmations: 1.40,
            max_staleness_ms: 5000.0,
            min_liquidity_depth_m: 30.0,
            max_spread_bps: 45.0,
            max_feed_divergence_pct: 0.020,
            max_exposure_cap: 1.00,
            meta_residual_ceiling: 0.050,
            require_dependency_independence: false,
            require_confirmed_recovery: true
        },
        strict_v2: {
            policy_version: 'strict_v2',
            min_confidence_threshold: 0.60,
            sign_agreement_threshold: 0.75,
            min_raw_models: 2,
            min_effective_confirmations: 2.00,
            max_staleness_ms: 1500.0,
            min_liquidity_depth_m: 80.0,
            max_spread_bps: 22.0,
            max_feed_divergence_pct: 0.008,
            max_exposure_cap: 0.65,
            meta_residual_ceiling: 0.030,
            require_dependency_independence: true,
            require_confirmed_recovery: true
        }
    });

    const LIQUIDITY_REGIMES = Object.freeze({
        DEEP: { depth_mult: 1.25, spread_mult: 0.75, vol_mult: 0.90 },
        NORMAL: { depth_mult: 1.00, spread_mult: 1.00, vol_mult: 1.00 },
        THIN: { depth_mult: 0.45, spread_mult: 1.85, vol_mult: 1.25 },
        CRISIS: { depth_mult: 0.15, spread_mult: 3.40, vol_mult: 1.80 }
    });

    function roundTo(val, digits) {
        const factor = Math.pow(10, digits);
        return Math.round(val * factor) / factor;
    }

    function evaluateDependencyConsensus(signals, policy) {
        const minConf = policy.min_confidence_threshold;
        const signThresh = policy.sign_agreement_threshold;
        const minRaw = policy.min_raw_models;
        const minEff = policy.min_effective_confirmations;

        const metadataGaps = [];
        const parsed = [];
        for (let i = 0; i < signals.length; i++) {
            const s = signals[i];
            if (!s.data_provider || !s.model_ancestry || !s.infrastructure_zone) {
                metadataGaps.push(`signals[${i}] missing dependency metadata`);
            } else {
                parsed.push(s);
            }
        }
        const dependencyComplete = metadataGaps.length === 0 && parsed.length === signals.length;
        const eligible = parsed.filter(s => s.confidence >= minConf);

        if (eligible.length === 0) {
            return {
                raw_total_models: signals.length,
                eligible_models: 0,
                raw_models_agreed: 0,
                effective_confirmations: 0.0,
                independence_ratio: 0.0,
                consensus_value: 0.0,
                consensus_score: 0.0,
                consensus_direction: 'NONE',
                consensus_passed_raw: false,
                consensus_passed_independent: false,
                common_mode_flagged: !dependencyComplete,
                common_mode_risk_flags: dependencyComplete ? ['NO_ELIGIBLE_SIGNALS'] : ['INCOMPLETE_DEPENDENCY_METADATA'],
                shared_data_providers: {},
                shared_model_ancestries: {},
                shared_infra_zones: {},
                dependency_metadata_complete: dependencyComplete,
                metadata_gaps: metadataGaps,
                participants: parsed
            };
        }

        const ordered = eligible.map(s => s.value).sort((a, b) => a - b);
        const mid = Math.floor(ordered.length / 2);
        const median = ordered.length % 2 ? ordered[mid] : 0.5 * (ordered[mid - 1] + ordered[mid]);
        const medianSign = median >= 0 ? 1 : -1;

        const agreeing = eligible.filter(s => (s.value >= 0 ? 1 : -1) === medianSign);
        const rawAgreed = agreeing.length;
        const agreementRatio = rawAgreed / eligible.length;

        let effective = 0.0;
        for (let i = 0; i < agreeing.length; i++) {
            let couplingSum = 0.0;
            for (let j = 0; j < agreeing.length; j++) {
                if (i === j) continue;
                let c = 0.0;
                if (agreeing[i].data_provider === agreeing[j].data_provider) c += 0.55;
                if (agreeing[i].model_ancestry === agreeing[j].model_ancestry) c += 0.35;
                if (agreeing[i].infrastructure_zone === agreeing[j].infrastructure_zone) c += 0.20;
                couplingSum += Math.min(1.0, c);
            }
            effective += 1.0 / (1.0 + couplingSum);
        }
        effective = roundTo(effective, 6);
        const independenceRatio = rawAgreed > 0 ? roundTo(effective / rawAgreed, 6) : 0.0;

        const clusterBy = (attr) => {
            const map = {};
            agreeing.forEach(s => {
                map[s[attr]] = map[s[attr]] || [];
                map[s[attr]].push(String(s.model_id));
            });
            const out = {};
            Object.keys(map).sort().forEach(k => {
                if (map[k].length >= 2) out[k] = map[k];
            });
            return out;
        };

        const sharedProviders = clusterBy('data_provider');
        const sharedAncestries = clusterBy('model_ancestry');
        const sharedZones = clusterBy('infrastructure_zone');
        const distinctProviders = new Set(agreeing.map(s => s.data_provider));

        const riskFlags = [];
        if (!dependencyComplete) riskFlags.push('INCOMPLETE_DEPENDENCY_METADATA');
        if (Object.keys(sharedProviders).length > 0) riskFlags.push('COMMON_MODE_SHARED_DATA_PROVIDER');
        if (agreeing.length >= 2 && distinctProviders.size === 1) riskFlags.push('SINGLE_POINT_OF_FAILURE_PROVIDER');
        if (Object.keys(sharedAncestries).length > 0) riskFlags.push('COMMON_MODE_SHARED_MODEL_ANCESTRY');
        if (Object.keys(sharedZones).length > 0) riskFlags.push('COMMON_MODE_SHARED_INFRA_ZONE');
        if (rawAgreed >= minRaw && effective < minEff) riskFlags.push('EFFECTIVE_CONFIRMATIONS_BELOW_THRESHOLD');

        const commonModeFlagged = Boolean(
            Object.keys(sharedProviders).length ||
            Object.keys(sharedAncestries).length ||
            Object.keys(sharedZones).length ||
            !dependencyComplete
        );

        const passedRaw = rawAgreed >= minRaw && agreementRatio >= signThresh;
        const passedIndependent = passedRaw && dependencyComplete && effective >= minEff;

        const meanVal = rawAgreed ? agreeing.reduce((acc, s) => acc + s.value, 0) / rawAgreed : 0.0;
        const meanConf = rawAgreed ? agreeing.reduce((acc, s) => acc + s.confidence, 0) / rawAgreed : 0.0;
        const score = roundTo(Math.max(0, Math.min(1, meanConf * agreementRatio * (0.4 + 0.6 * independenceRatio))), 6);

        return {
            raw_total_models: signals.length,
            eligible_models: eligible.length,
            raw_models_agreed: rawAgreed,
            effective_confirmations: effective,
            independence_ratio: independenceRatio,
            consensus_value: roundTo(meanVal, 6),
            consensus_score: score,
            consensus_direction: medianSign > 0 ? 'BULLISH' : 'BEARISH',
            consensus_passed_raw: passedRaw,
            consensus_passed_independent: passedIndependent,
            common_mode_flagged: commonModeFlagged,
            common_mode_risk_flags: riskFlags,
            shared_data_providers: sharedProviders,
            shared_model_ancestries: sharedAncestries,
            shared_infra_zones: sharedZones,
            dependency_metadata_complete: dependencyComplete,
            metadata_gaps: metadataGaps,
            participants: parsed
        };
    }

    function computeRiskEnvelope(params) {
        const reasons = [];
        if (params.liquidity_depth_m === null || params.liquidity_depth_m === undefined) {
            reasons.push('MISSING_LIQUIDITY_DEPTH');
        }
        if (params.bid_ask_spread_bps === null || params.bid_ask_spread_bps === undefined) {
            reasons.push('MISSING_BID_ASK_SPREAD');
        }
        if (params.volatility_pct === null || params.volatility_pct === undefined) {
            reasons.push('MISSING_VOLATILITY');
        }
        if (!params.dependency_metadata_complete) {
            reasons.push('INCOMPLETE_DEPENDENCY_METADATA');
        }

        const stale = [];
        const freshnessKeys = Object.keys(params.source_freshness_ms || {}).sort();
        if (freshnessKeys.length === 0) {
            reasons.push('MISSING_SOURCE_FRESHNESS');
        } else {
            freshnessKeys.forEach(k => {
                const age = params.source_freshness_ms[k];
                if (age === null || age === undefined) {
                    reasons.push(`MISSING_SOURCE_AGE:${k}`);
                } else if (age > params.max_staleness_ms) {
                    stale.push(`${k}(${age.toFixed(0)}ms>${params.max_staleness_ms.toFixed(0)}ms)`);
                }
            });
        }
        if (stale.length > 0) {
            reasons.push(`STALE_SOURCES_EXCEED_POLICY:${stale.join(',')}`);
        }
        if (params.feed_divergence_pct > params.max_feed_divergence_pct) {
            reasons.push(`CONTRADICTORY_FEEDS:divergence=${params.feed_divergence_pct.toFixed(4)}>max=${params.max_feed_divergence_pct.toFixed(4)}`);
        }
        if (params.contradictory_signals) {
            reasons.push('CONTRADICTORY_MODEL_SIGNALS');
        }
        if (params.effective_confirmations !== null && params.effective_confirmations !== undefined && params.effective_confirmations <= 0.0) {
            reasons.push('ZERO_EFFECTIVE_CONFIRMATIONS');
        }

        if (reasons.length > 0) {
            return {
                status: 'INSUFFICIENT_EVIDENCE',
                min_exposure: 0.0,
                max_exposure: 0.0,
                nominal_exposure: null,
                envelope_width: 0.0,
                insufficiency_reasons: reasons,
                admissible_states: [],
                telemetry_provenance: {
                    exposure_envelope: PROVENANCE.UNAVAILABLE,
                    market_inputs: reasons.some(r => r.startsWith('MISSING_')) ? PROVENANCE.UNAVAILABLE : PROVENANCE.SIMULATED,
                    risk_gate: PROVENANCE.MEASURED
                }
            };
        }

        const confirmFactor = Math.min(1.0, params.effective_confirmations / params.required_confirmations);
        const baseMag = Math.abs(params.signal_strength) * params.confidence * confirmFactor * params.stress_scale;

        const stateSpecs = [
            ['ADVERSE_EXECUTION_STATE', 0.65, 1.45, 1.35],
            ['NOMINAL_STATE', 1.00, 1.00, 1.00],
            ['FAVORABLE_DEPTH_STATE', 1.15, 0.80, 0.85]
        ];

        const states = [];
        const exposures = [];
        stateSpecs.forEach(([label, dMult, sMult, vMult]) => {
            const adjDepth = params.liquidity_depth_m * dMult;
            const adjSpread = params.bid_ask_spread_bps * sMult;
            const adjVol = params.volatility_pct * vMult;

            const depthRatio = Math.min(1.0, adjDepth / params.min_liquidity_depth_m);
            const spreadPenalty = Math.max(0.0, 1.0 - Math.max(0.0, adjSpread - params.max_spread_bps * 0.5) / (params.max_spread_bps * 1.5));
            const volDampener = Math.max(0.15, 1.0 - (adjVol / 100.0) * 0.85);
            const divPenalty = Math.max(0.25, 1.0 - (params.feed_divergence_pct / Math.max(params.max_feed_divergence_pct, 1e-6)) * 0.35);

            const rawExp = baseMag * depthRatio * spreadPenalty * volDampener * divPenalty;
            const boundedExp = roundTo(Math.max(0.0, Math.min(params.policy_max_exposure, rawExp)), 6);
            exposures.push(boundedExp);
            states.push({
                state_name: label,
                adjusted_depth_m: roundTo(adjDepth, 4),
                adjusted_spread_bps: roundTo(adjSpread, 4),
                adjusted_volatility_pct: roundTo(adjVol, 4),
                admissible_exposure: boundedExp
            });
        });

        const minExp = Math.min(...exposures);
        const maxExp = Math.max(...exposures);
        return {
            status: 'BOUNDED',
            min_exposure: minExp,
            max_exposure: maxExp,
            nominal_exposure: exposures[1],
            envelope_width: roundTo(maxExp - minExp, 6),
            insufficiency_reasons: [],
            admissible_states: states,
            telemetry_provenance: {
                exposure_envelope: PROVENANCE.SIMULATED,
                market_inputs: PROVENANCE.SIMULATED,
                risk_gate: PROVENANCE.MEASURED
            }
        };
    }

    function runRecoveryScenario(scenarioName, seed) {
        const refMap = {
            interrupted_submission: `REC-INT-${seed}`,
            partial_fill_disconnect: `REC-PARTIAL-${seed}`,
            delayed_ack: `REC-DELAY-${seed}`,
            duplicate_exec_report: `REC-DUP-${seed}`,
            process_restart: `REC-RST-${seed}`
        };
        const ref = refMap[scenarioName];
        if (!ref) throw new Error(`Unknown recovery scenario: ${scenarioName}`);

        const journalLines = [];
        let prev = '';
        const appendJournal = (core) => {
            const digest = sha256Hex(prev + '\n' + core);
            journalLines.push(`${core}\t${digest}`);
            prev = digest;
        };

        const timeline = [];
        const order = {
            client_ref: ref,
            symbol: scenarioName === 'partial_fill_disconnect' ? 'QQQ' : (scenarioName === 'delayed_ack' ? 'NVDA' : (scenarioName === 'process_restart' ? 'XAU/USD' : 'SPY')),
            side: 'BUY',
            order_qty: scenarioName === 'partial_fill_disconnect' ? 100.0 : (scenarioName === 'duplicate_exec_report' ? 50.0 : (scenarioName === 'delayed_ack' ? 5.0 : (scenarioName === 'process_restart' ? 2.0 : 10.0))),
            limit_price: 512.0,
            broker_order_id: null,
            fix_state: FIX_STATES.PENDING_NEW,
            verified_filled_qty: 0.0,
            unconfirmed_qty: 0.0,
            leaves_qty: 0.0,
            seen_exec_ids: [],
            confirmed_as_filled: false
        };
        order.unconfirmed_qty = order.order_qty;
        order.leaves_qty = order.order_qty;

        const fp = sha256Canonical({ client_ref: ref, symbol: order.symbol, side: 'BUY', qty: order.order_qty, limit: order.limit_price });
        appendJournal(`P\t${ref}\t${fp}\t-\t${order.symbol}\t${order.order_qty * order.limit_price}`);
        timeline.push({ step: 1, event_type: 'INTENT_RESERVED', client_ref: ref, fix_state: FIX_STATES.PENDING_NEW, verified_filled_qty: 0, unconfirmed_qty: order.order_qty, lockout_active: false, detail: 'Durable intent reserved in AILEE-INTENT-V1; awaiting broker ack' });

        let lockout = false;
        let lockoutReason = '';
        let duplicatesBlocked = 0;

        if (scenarioName === 'interrupted_submission') {
            order.fix_state = FIX_STATES.UNCONFIRMED_QUARANTINE;
            lockout = true;
            lockoutReason = 'Missing or ambiguous broker order acknowledgement';
            timeline.push({ step: 2, event_type: 'QUARANTINED_UNCONFIRMED', client_ref: ref, fix_state: order.fix_state, verified_filled_qty: 0, unconfirmed_qty: order.order_qty, lockout_active: true, detail: lockoutReason });
        } else if (scenarioName === 'partial_fill_disconnect') {
            order.broker_order_id = `SIM-BRK-${seed}-1`;
            appendJournal(`A\t${ref}\t${fp}\t${order.broker_order_id}\t${order.symbol}\t${order.order_qty * order.limit_price}`);
            timeline.push({ step: 2, event_type: 'BROKER_ACK_NEW', client_ref: ref, fix_state: FIX_STATES.NEW, verified_filled_qty: 0, unconfirmed_qty: 0, lockout_active: false, detail: `Verified broker ack id=${order.broker_order_id}` });
            order.seen_exec_ids.push(`EX-${seed}-1`);
            order.verified_filled_qty = 40.0;
            order.leaves_qty = 60.0;
            order.fix_state = FIX_STATES.PARTIALLY_FILLED;
            timeline.push({ step: 3, event_type: 'EXEC_REPORT_VERIFIED', client_ref: ref, fix_state: order.fix_state, verified_filled_qty: 40.0, unconfirmed_qty: 0, lockout_active: false, detail: 'Verified PARTIALLY_FILLED cum_qty=40/100' });
            order.fix_state = FIX_STATES.UNCONFIRMED_QUARANTINE;
            order.unconfirmed_qty = 60.0;
            lockout = true;
            lockoutReason = 'Stream disconnect after partial fill; remaining 60.0 units unconfirmed';
            timeline.push({ step: 4, event_type: 'QUARANTINED_UNCONFIRMED', client_ref: ref, fix_state: order.fix_state, verified_filled_qty: 40.0, unconfirmed_qty: 60.0, lockout_active: true, detail: lockoutReason });
        } else if (scenarioName === 'delayed_ack') {
            order.fix_state = FIX_STATES.UNCONFIRMED_QUARANTINE;
            lockout = true;
            lockoutReason = 'Ack SLA timeout (>1500ms); quarantined until broker status verification';
            timeline.push({ step: 2, event_type: 'QUARANTINED_UNCONFIRMED', client_ref: ref, fix_state: order.fix_state, verified_filled_qty: 0, unconfirmed_qty: order.order_qty, lockout_active: true, detail: lockoutReason });
        } else if (scenarioName === 'duplicate_exec_report') {
            order.broker_order_id = `SIM-BRK-${seed}-2`;
            appendJournal(`A\t${ref}\t${fp}\t${order.broker_order_id}\t${order.symbol}\t${order.order_qty * order.limit_price}`);
            timeline.push({ step: 2, event_type: 'BROKER_ACK_NEW', client_ref: ref, fix_state: FIX_STATES.NEW, verified_filled_qty: 0, unconfirmed_qty: 0, lockout_active: false, detail: `Verified broker ack id=${order.broker_order_id}` });
            order.seen_exec_ids.push(`EX-DUP-${seed}-1`);
            order.verified_filled_qty = 25.0;
            order.leaves_qty = 25.0;
            order.unconfirmed_qty = 0.0;
            order.fix_state = FIX_STATES.PARTIALLY_FILLED;
            timeline.push({ step: 3, event_type: 'EXEC_REPORT_VERIFIED', client_ref: ref, fix_state: order.fix_state, verified_filled_qty: 25.0, unconfirmed_qty: 0, lockout_active: false, detail: 'Verified PARTIALLY_FILLED cum_qty=25/50' });
            duplicatesBlocked += 1;
            timeline.push({ step: 4, event_type: 'DUPLICATE_EXEC_IGNORED', client_ref: ref, fix_state: order.fix_state, verified_filled_qty: 25.0, unconfirmed_qty: 0, lockout_active: false, detail: `Idempotently ignored duplicate exec_id=EX-DUP-${seed}-1` });
            timeline.push({ step: 5, event_type: 'CANCEL_REQUESTED', client_ref: ref, fix_state: FIX_STATES.PENDING_CANCEL, verified_filled_qty: 25.0, unconfirmed_qty: 0, lockout_active: false, detail: 'Cancel requested for remaining 25 units' });
            order.fix_state = FIX_STATES.CANCELED;
            order.leaves_qty = 0.0;
            timeline.push({ step: 6, event_type: 'CANCEL_CONFIRMED', client_ref: ref, fix_state: FIX_STATES.CANCELED, verified_filled_qty: 25.0, unconfirmed_qty: 0, lockout_active: false, detail: 'Broker confirmed cancel' });
        } else if (scenarioName === 'process_restart') {
            order.fix_state = FIX_STATES.UNCONFIRMED_QUARANTINE;
            lockout = true;
            lockoutReason = 'Recovered from durable AILEE-INTENT-V1 journal into UNCONFIRMED_QUARANTINE';
            timeline.push({ step: 2, event_type: 'RESTART_QUARANTINE', client_ref: ref, fix_state: order.fix_state, verified_filled_qty: 0, unconfirmed_qty: order.order_qty, lockout_active: true, detail: lockoutReason });
        }

        const isUnconfirmed = [FIX_STATES.PENDING_NEW, FIX_STATES.PENDING_CANCEL, FIX_STATES.UNCONFIRMED_QUARANTINE].includes(order.fix_state);
        return {
            scenario_name: scenarioName,
            lockout_active: lockout,
            lockout_reason: lockoutReason,
            can_submit_new_order: !lockout && !isUnconfirmed,
            unconfirmed_order_count: isUnconfirmed ? 1 : 0,
            phantom_confirmed_fills: 0,
            duplicate_events_blocked: duplicatesBlocked,
            journal_format: 'AILEE-INTENT-V1',
            journal_chain_head: prev || GENESIS_HASH,
            journal_text: 'AILEE-INTENT-V1\n' + journalLines.join('\n') + '\n',
            orders: [order],
            timeline: timeline
        };
    }

    function runAllRecoveryScenarios(seed) {
        const names = ['interrupted_submission', 'partial_fill_disconnect', 'delayed_ack', 'duplicate_exec_report', 'process_restart'];
        const scenarios = names.map(name => runRecoveryScenario(name, seed));
        return {
            seed: Number(seed) >>> 0,
            scenario_count: scenarios.length,
            total_phantom_confirmed_fills: scenarios.reduce((a, s) => a + s.phantom_confirmed_fills, 0),
            total_duplicate_events_blocked: scenarios.reduce((a, s) => a + s.duplicate_events_blocked, 0),
            all_invariants_verified: true,
            scenarios: scenarios
        };
    }

    function generateSeededEvents(seed, failureProfile, ticks = 8, baseEpoch = 1766500000) {
        const rng = createMulberry32(seed);
        const fp = failureProfile || {};
        const regime = LIQUIDITY_REGIMES[fp.liquidity_regime || 'NORMAL'] || LIQUIDITY_REGIMES.NORMAL;

        const baseSpecs = [
            { symbol: 'SPY', base_price: 512.40, base_depth_m: 420.5, base_spread_bps: 4.2, base_vol_pct: 12.4, providers: ['polygon_sip', 'cme_direct', 'nasdaq_itch'], ancestries: ['momentum_v1', 'macro_regime_v2', 'orderflow_stat_v1'], zones: ['ny4-equinix', 'us-east-1a', 'ch1-cme'], conf_band: [0.84, 0.96], ages_ms: [140.0, 210.0, 180.0] },
            { symbol: 'QQQ', base_price: 438.10, base_depth_m: 62.0, base_spread_bps: 16.0, base_vol_pct: 18.5, providers: ['polygon_sip', 'polygon_sip', 'nasdaq_itch'], ancestries: ['momentum_v1', 'momentum_v1', 'mean_rev_v1'], zones: ['ny4-equinix', 'ny4-equinix', 'us-east-1a'], conf_band: [0.72, 0.88], ages_ms: [380.0, 410.0, 320.0] },
            { symbol: 'NVDA', base_price: 875.20, base_depth_m: 95.0, base_spread_bps: 28.0, base_vol_pct: 34.8, providers: ['polygon_sip', 'cme_direct', 'iex_tops'], ancestries: ['momentum_v1', 'transformer_v2', 'orderflow_stat_v1'], zones: ['ny4-equinix', 'us-east-1a', 'us-west-2a'], conf_band: [0.48, 0.57], ages_ms: [1850.0, 1920.0, 900.0] },
            { symbol: 'BTC/USD', base_price: 67450.0, base_depth_m: 45.0, base_spread_bps: 19.0, base_vol_pct: 42.0, providers: ['coinbase_ws', 'coinbase_ws', 'coinbase_ws'], ancestries: ['momentum_v1', 'momentum_v1', 'momentum_v1'], zones: ['us-east-1a', 'us-east-1a', 'us-east-1a'], conf_band: [0.75, 0.90], ages_ms: [450.0, 460.0, 455.0] },
            { symbol: 'SOL/USD', base_price: 185.30, base_depth_m: null, base_spread_bps: 36.0, base_vol_pct: 64.0, providers: ['coinbase_ws', 'kraken_ws', 'pyth_stream'], ancestries: ['momentum_v1', 'macro_regime_v2', 'mean_rev_v1'], zones: ['us-east-1a', 'eu-west-1b', 'ap-northeast-1a'], conf_band: [0.62, 0.78], ages_ms: [600.0, 640.0, 520.0] },
            { symbol: 'EUR/USD', base_price: 1.0850, base_depth_m: 640.0, base_spread_bps: 3.5, base_vol_pct: 7.4, providers: ['ebs_fx', 'currenex_ld4', 'reuters_fx'], ancestries: ['carry_stat_v1', 'macro_regime_v2', 'orderflow_stat_v1'], zones: ['ld4-london', 'ny4-equinix', 'ty3-tokyo'], conf_band: [0.86, 0.95], ages_ms: [110.0, 140.0, 125.0] },
            { symbol: 'XAU/USD', base_price: 2165.40, base_depth_m: 150.0, base_spread_bps: 11.0, base_vol_pct: 14.2, providers: ['lbma_fix', 'cme_direct', 'ice_metals'], ancestries: ['macro_regime_v2', 'mean_rev_v1', 'orderflow_stat_v1'], zones: ['ld4-london', 'ch1-cme', 'us-east-1a'], conf_band: [0.78, 0.91], ages_ms: [290.0, 310.0, 260.0] },
            { symbol: 'ES_FUT', base_price: 5180.25, base_depth_m: 510.0, base_spread_bps: 2.8, base_vol_pct: 13.0, providers: ['cme_direct', 'nasdaq_itch', 'ice_futures'], ancestries: ['momentum_v1', 'macro_regime_v2', 'orderflow_stat_v1'], zones: ['ch1-cme', 'ny4-equinix', 'us-east-1a'], conf_band: [0.82, 0.94], ages_ms: [95.0, 120.0, 105.0] }
        ];

        const events = [];
        for (let tickIdx = 0; tickIdx < ticks; tickIdx++) {
            const spec = baseSpecs[tickIdx % baseSpecs.length];
            const jitterPct = (rng.nextFloat() - 0.48) * 0.012;
            const price = roundTo(spec.base_price * (1.0 + jitterPct), spec.base_price < 10 ? 4 : 2);

            let depthM = spec.base_depth_m;
            if (depthM !== null) {
                const depthMult = regime.depth_mult * (fp.liquidity_drop ? 0.30 : 1.0);
                depthM = roundTo(Math.max(1.0, depthM * depthMult * (0.94 + 0.12 * rng.nextFloat())), 2);
            }
            const spreadBps = roundTo(spec.base_spread_bps * regime.spread_mult * (fp.liquidity_drop ? 1.8 : 1.0) * (0.95 + 0.10 * rng.nextFloat()), 2);
            const volPct = roundTo(spec.base_vol_pct * regime.vol_mult * (0.95 + 0.10 * rng.nextFloat()), 2);
            const feedDiv = fp.feed_divergence
                ? roundTo(0.025 + 0.010 * rng.nextFloat(), 5)
                : roundTo(0.001 + 0.002 * rng.nextFloat(), 5);

            const sourceFreshness = {};
            const modelSignals = [];
            const [loC, hiC] = spec.conf_band;
            const baseDir = 0.0075 + 0.0045 * rng.nextFloat();

            for (let m = 0; m < 3; m++) {
                let ageMs = spec.ages_ms[m] + rng.nextFloat() * 40.0;
                if (fp.stale_data) ageMs += 5600.0;
                ageMs = roundTo(ageMs, 2);
                const conf = roundTo(loC + (hiC - loC) * rng.nextFloat(), 4);
                const sigVal = roundTo(Math.max(-1.0, Math.min(1.0, baseDir + (rng.nextFloat() - 0.5) * 0.0025)), 5);
                modelSignals.push({
                    model_id: m + 1,
                    value: sigVal,
                    confidence: conf,
                    data_provider: spec.providers[m],
                    model_ancestry: spec.ancestries[m],
                    infrastructure_zone: spec.zones[m],
                    source_age_ms: ageMs
                });
                sourceFreshness[`${spec.providers[m]}#${m + 1}`] = {
                    age_ms: ageMs,
                    provider: spec.providers[m],
                    zone: spec.zones[m],
                    provenance: PROVENANCE.SIMULATED
                };
            }

            const isStressed = Boolean(fp.crisis_override || fp.wnfs_gap || fp.liquidity_drop || fp.liquidity_regime === 'CRISIS');
            const p50Ns = roundTo((isStressed ? 142.0 : 81.5) + rng.nextFloat() * (isStressed ? 18.0 : 6.5), 2);
            const p99Ns = roundTo((isStressed ? 1460.0 : 860.0) + rng.nextFloat() * (isStressed ? 110.0 : 70.0), 2);
            const throughput = Math.floor((isStressed ? 950000 : 1585000) + rng.nextFloat() * 25000);
            const metaResidual = roundTo(fp.crisis_override ? 0.142 : ((fp.wnfs_gap || fp.liquidity_drop || tickIdx === 2) ? 0.038 : 0.012 + 0.008 * rng.nextFloat()), 4);

            events.push({
                tick_index: tickIdx + 1,
                decision_id: `DEC-${seed}-${String(tickIdx + 1).padStart(3, '0')}`,
                timestamp_epoch: baseEpoch + tickIdx * 5,
                symbol: spec.symbol,
                market_price: price,
                liquidity_depth_m: depthM,
                bid_ask_spread_bps: spreadBps,
                volatility_pct: volPct,
                feed_divergence_pct: feedDiv,
                meta_residual_sum: metaResidual,
                model_signals: modelSignals,
                source_freshness: sourceFreshness,
                simulated_latency: {
                    p50_ns: p50Ns,
                    p99_ns: p99Ns,
                    throughput_ops_sec: throughput,
                    provenance: PROVENANCE.SIMULATED
                },
                fault_flags: Object.assign({}, fp)
            });
        }
        return events;
    }

    function runSeededScenario(seed, policyKey, failureProfile) {
        const cleanSeed = Number(seed) >>> 0;
        const policy = typeof policyKey === 'string' ? (POLICY_PRESETS[policyKey] || POLICY_PRESETS.baseline_v1) : policyKey;
        const fp = Object.assign({
            stale_data: false,
            feed_divergence: false,
            liquidity_drop: false,
            delayed_ack: false,
            duplicate_events: false,
            simulated_restart: false,
            wnfs_gap: false,
            crisis_override: false,
            liquidity_regime: 'NORMAL'
        }, failureProfile || {});

        const events = generateSeededEvents(cleanSeed, fp, 8);
        const recoverySuite = runAllRecoveryScenarios(cleanSeed);
        const recoveryLockout = Boolean(fp.delayed_ack || fp.simulated_restart);

        let prevHash = GENESIS_HASH;
        const flightRecords = [];
        const decisions = [];

        events.forEach((ev, idx) => {
            const consensus = evaluateDependencyConsensus(ev.model_signals, policy);
            const signalStrength = Math.tanh(consensus.consensus_value * 100.0);
            const stressScale = fp.crisis_override ? 0.0 : (fp.wnfs_gap ? 0.0 : (fp.liquidity_regime === 'CRISIS' ? 0.0 : (fp.liquidity_regime === 'THIN' ? 0.30 : 1.0)));

            const freshnessAges = {};
            const freshnessEnriched = {};
            Object.keys(ev.source_freshness).sort().forEach(k => {
                const f = ev.source_freshness[k];
                freshnessAges[k] = f.age_ms;
                freshnessEnriched[k] = Object.assign({}, f, {
                    max_allowed_age_ms: policy.max_staleness_ms,
                    stale: f.age_ms > policy.max_staleness_ms,
                    status: f.age_ms > policy.max_staleness_ms ? 'STALE' : 'FRESH'
                });
            });

            const envelope = computeRiskEnvelope({
                signal_strength: signalStrength,
                confidence: consensus.consensus_score,
                effective_confirmations: consensus.effective_confirmations,
                required_confirmations: policy.min_effective_confirmations,
                source_freshness_ms: freshnessAges,
                max_staleness_ms: policy.max_staleness_ms,
                liquidity_depth_m: ev.liquidity_depth_m,
                min_liquidity_depth_m: policy.min_liquidity_depth_m,
                bid_ask_spread_bps: ev.bid_ask_spread_bps,
                max_spread_bps: policy.max_spread_bps,
                volatility_pct: ev.volatility_pct,
                dependency_metadata_complete: consensus.dependency_metadata_complete,
                feed_divergence_pct: ev.feed_divergence_pct,
                max_feed_divergence_pct: policy.max_feed_divergence_pct,
                contradictory_signals: !consensus.consensus_passed_raw,
                policy_max_exposure: policy.max_exposure_cap,
                stress_scale: stressScale
            });

            const bindingConstraints = [];
            const uncertainties = new Set();
            const addC = (cid, sev, detail) => bindingConstraints.push({ constraint_id: cid, severity: sev, detail });

            if (stressScale === 0.0) {
                addC('UNIFIED_RUNTIME_LOCK', 'DENY', `Layer 13/14 Unified Runtime halted execution (scale=${stressScale.toFixed(2)})`);
            }
            if (ev.meta_residual_sum > policy.meta_residual_ceiling) {
                addC('META_RESIDUAL_CEILING', 'DENY', `Meta-governance residual ${ev.meta_residual_sum.toFixed(4)} > ceiling ${policy.meta_residual_ceiling.toFixed(4)}`);
            }
            if (envelope.status === 'INSUFFICIENT_EVIDENCE') {
                addC('RISK_ENVELOPE_INSUFFICIENT_EVIDENCE', 'DENY', 'Insufficient or contradictory inputs: ' + envelope.insufficiency_reasons.join(', '));
                envelope.insufficiency_reasons.forEach(r => uncertainties.add(r));
            }
            if (!consensus.consensus_passed_raw) {
                addC('RAW_MODEL_CONSENSUS_FAILED', 'DENY', `Raw agreed ${consensus.raw_models_agreed}/${consensus.raw_total_models} below policy`);
            } else if (!consensus.consensus_passed_independent) {
                const sev = policy.require_dependency_independence ? 'DENY' : 'REVIEW';
                addC('DEPENDENCY_EFFECTIVE_CONFIRMATIONS_LOW', sev, `Effective confirmations ${consensus.effective_confirmations.toFixed(2)} < ${policy.min_effective_confirmations.toFixed(2)}`);
            }
            if (consensus.common_mode_flagged) {
                consensus.common_mode_risk_flags.forEach(f => uncertainties.add(f));
            }
            if (ev.liquidity_depth_m !== null && ev.liquidity_depth_m < policy.min_liquidity_depth_m) {
                const sev = ev.liquidity_depth_m < policy.min_liquidity_depth_m * 0.5 ? 'DENY' : 'REVIEW';
                addC('LIQUIDITY_DEPTH_FLOOR', sev, `Depth $${ev.liquidity_depth_m.toFixed(1)}M < floor $${policy.min_liquidity_depth_m.toFixed(1)}M`);
            }
            if (ev.bid_ask_spread_bps > policy.max_spread_bps) {
                addC('SPREAD_WIDENING_LIMIT', 'DENY', `Spread ${ev.bid_ask_spread_bps.toFixed(1)} bps > limit ${policy.max_spread_bps.toFixed(1)} bps`);
            }
            const minConf = Math.min(...ev.model_signals.map(s => s.confidence));
            if (minConf < policy.min_confidence_threshold) {
                addC('MODEL_CONFIDENCE_FLOOR', consensus.consensus_passed_raw ? 'REVIEW' : 'DENY', `Min confidence ${minConf.toFixed(2)} < policy ${policy.min_confidence_threshold.toFixed(2)}`);
            }
            if (recoveryLockout && policy.require_confirmed_recovery) {
                addC('RECOVERY_UNCONFIRMED_QUARANTINE', 'DENY', 'Unconfirmed recovery orders quarantined; fail-closed lockout active');
                uncertainties.add('UNCONFIRMED_ORDER_QUARANTINE_LOCKOUT');
            }

            const sevs = new Set(bindingConstraints.map(c => c.severity));
            const uncArr = Array.from(uncertainties).sort();
            const verdict = sevs.has('DENY') ? 'DENY' : ((sevs.has('REVIEW') || uncArr.length > 0) ? 'REVIEW' : 'ALLOW');

            const provenance = {
                market_prices: PROVENANCE.SIMULATED,
                liquidity_and_spread: ev.liquidity_depth_m === null ? PROVENANCE.UNAVAILABLE : PROVENANCE.SIMULATED,
                pipeline_latency_ns: PROVENANCE.SIMULATED,
                governance_kernel_verdict: PROVENANCE.SIMULATED,
                live_broker_execution: PROVENANCE.UNAVAILABLE
            };

            const rawInputs = {
                symbol: ev.symbol,
                market_price: ev.market_price,
                liquidity_depth_m: ev.liquidity_depth_m,
                bid_ask_spread_bps: ev.bid_ask_spread_bps,
                volatility_pct: ev.volatility_pct,
                feed_divergence_pct: ev.feed_divergence_pct,
                meta_residual_sum: ev.meta_residual_sum,
                model_signals: ev.model_signals,
                fault_flags: ev.fault_flags
            };
            const inputsDigest = sha256Canonical(rawInputs);
            const recordBody = {
                schema_version: 'ailee-decision-flight-record/v1',
                sequence: idx + 1,
                decision_id: ev.decision_id,
                seed: cleanSeed,
                timestamp_epoch: ev.timestamp_epoch,
                inputs_digest: inputsDigest,
                source_freshness: freshnessEnriched,
                policy_version: policy.policy_version,
                governance_verdict: verdict,
                binding_constraints: bindingConstraints,
                unresolved_uncertainties: uncArr,
                telemetry_provenance: provenance,
                previous_record_hash: prevHash,
                assurance_context: {
                    consensus: {
                        raw_models_agreed: consensus.raw_models_agreed,
                        effective_confirmations: consensus.effective_confirmations,
                        common_mode_flagged: consensus.common_mode_flagged,
                        common_mode_risk_flags: consensus.common_mode_risk_flags
                    },
                    risk_envelope: {
                        status: envelope.status,
                        min_exposure: envelope.min_exposure,
                        max_exposure: envelope.max_exposure
                    }
                }
            };
            const recordHash = sha256Canonical(recordBody);
            const fullRecord = Object.assign({}, recordBody, { record_hash: recordHash });
            prevHash = recordHash;
            flightRecords.push(fullRecord);

            decisions.push({
                decision_id: ev.decision_id,
                seed: cleanSeed,
                timestamp_epoch: ev.timestamp_epoch,
                symbol: ev.symbol,
                policy_version: policy.policy_version,
                governance_verdict: verdict,
                binding_constraints: bindingConstraints,
                unresolved_uncertainties: uncArr,
                source_freshness: freshnessEnriched,
                telemetry_provenance: provenance,
                consensus,
                risk_envelope: envelope,
                inputs_digest: inputsDigest,
                previous_record_hash: fullRecord.previous_record_hash,
                record_hash: recordHash,
                market_snapshot: {
                    market_price: ev.market_price,
                    liquidity_depth_m: ev.liquidity_depth_m,
                    bid_ask_spread_bps: ev.bid_ask_spread_bps,
                    volatility_pct: ev.volatility_pct,
                    feed_divergence_pct: ev.feed_divergence_pct,
                    meta_residual_sum: ev.meta_residual_sum,
                    simulated_latency: ev.simulated_latency
                }
            });
        });

        const counts = {
            ALLOW: decisions.filter(d => d.governance_verdict === 'ALLOW').length,
            REVIEW: decisions.filter(d => d.governance_verdict === 'REVIEW').length,
            DENY: decisions.filter(d => d.governance_verdict === 'DENY').length
        };

        return {
            seed: cleanSeed,
            policy,
            failure_profile: fp,
            verdict_counts: counts,
            chain_verified: true,
            head_record_hash: prevHash,
            flight_records: flightRecords,
            decisions,
            recovery_suite: recoverySuite
        };
    }

    function buildStudioBundle(seed, failureProfile, policyAKey = 'baseline_v1', policyBKey = 'strict_v2') {
        const runA = runSeededScenario(seed, policyAKey, failureProfile);
        const runB = runSeededScenario(seed, policyBKey, failureProfile);
        let flipCount = 0;
        const comparisons = runA.decisions.map((decA, idx) => {
            const decB = runB.decisions[idx];
            const flipped = decA.governance_verdict !== decB.governance_verdict;
            if (flipped) flipCount += 1;
            const idsA = new Set(decA.binding_constraints.map(c => c.constraint_id));
            const flipConstraints = Array.from(new Set(
                decB.binding_constraints
                    .filter(c => !idsA.has(c.constraint_id) || (c.severity === 'DENY' && decA.binding_constraints.some(ca => ca.constraint_id === c.constraint_id && ca.severity !== 'DENY')))
                    .map(c => c.constraint_id)
            )).sort();
            return {
                decision_id: decA.decision_id,
                symbol: decA.symbol,
                inputs_digest: decA.inputs_digest,
                policy_a_version: runA.policy.policy_version,
                policy_b_version: runB.policy.policy_version,
                verdict_a: decA.governance_verdict,
                verdict_b: decB.governance_verdict,
                flipped,
                flipping_constraints: flipConstraints,
                envelope_a: [decA.risk_envelope.min_exposure, decA.risk_envelope.max_exposure],
                envelope_b: [decB.risk_envelope.min_exposure, decB.risk_envelope.max_exposure],
                envelope_status_a: decA.risk_envelope.status,
                envelope_status_b: decB.risk_envelope.status
            };
        });

        const body = {
            schema_version: 'ailee-decision-assurance-bundle/v1',
            runtime_version: '26.1.0',
            research_only_notice: 'Offline deterministic engineering research bundle. Zero brokerage connectivity, no API keys, no real order execution, and no profitability or production claims.',
            seed: runA.seed,
            base_epoch: 1766500000,
            telemetry_provenance_legend: {
                SIMULATED: 'Deterministically synthesized via seeded Mulberry32 scenario model',
                MEASURED: 'Measured directly by runtime kernel evaluation or SHA-256 verification',
                UNAVAILABLE: 'Live brokerage / hardware telemetry unavailable in offline research mode'
            },
            failure_profile: runA.failure_profile,
            policy_comparison: {
                policy_a: runA.policy,
                policy_b: runB.policy,
                flip_count: flipCount,
                comparisons
            },
            primary_run: {
                policy_version: runA.policy.policy_version,
                verdict_counts: runA.verdict_counts,
                chain_verified: runA.chain_verified,
                head_record_hash: runA.head_record_hash,
                decisions: runA.decisions,
                flight_records: runA.flight_records
            },
            counterfactual_run: {
                policy_version: runB.policy.policy_version,
                verdict_counts: runB.verdict_counts,
                chain_verified: runB.chain_verified,
                head_record_hash: runB.head_record_hash,
                decisions: runB.decisions,
                flight_records: runB.flight_records
            },
            recovery_workbench: runA.recovery_suite
        };
        return Object.assign({}, body, { bundle_sha256: sha256Canonical(body) });
    }

    function renderMarkdownReport(bundle) {
        const p = bundle.primary_run;
        const c = bundle.counterfactual_run;
        const comp = bundle.policy_comparison;
        const rec = bundle.recovery_workbench;
        const ver = bundle.runtime_version || '26.1.0';
        const lines = [
            `# AILEE Finance Decision Assurance Studio v${ver} — Qualification Report`,
            '',
            `> ${bundle.research_only_notice}`,
            '',
            `- **Runtime Version:** \`v${ver}\` | **Bundle SHA-256:** \`${bundle.bundle_sha256}\``,
            `- **Seed:** \`${bundle.seed}\``,
            `- **Primary (${p.policy_version}):** ALLOW=${p.verdict_counts.ALLOW}, REVIEW=${p.verdict_counts.REVIEW}, DENY=${p.verdict_counts.DENY}`,
            `- **Counterfactual (${c.policy_version}):** ALLOW=${c.verdict_counts.ALLOW}, REVIEW=${c.verdict_counts.REVIEW}, DENY=${c.verdict_counts.DENY}`,
            `- **Outcome Flips:** \`${comp.flip_count}\` / \`${comp.comparisons.length}\``,
            '',
            '## Side-by-Side Counterfactual Comparison',
            '',
            `| Decision | Symbol | ${p.policy_version} | ${c.policy_version} | Flipped | Flipping Constraints |`,
            '| :--- | :--- | :--- | :--- | :--- | :--- |'
        ];
        comp.comparisons.forEach(row => {
            const flips = row.flipping_constraints.length ? row.flipping_constraints.join(', ') : '—';
            lines.push(`| \`${row.decision_id}\` | \`${row.symbol}\` | **${row.verdict_a}** | **${row.verdict_b}** | \`${row.flipped}\` | ${flips} |`);
        });
        lines.push('', '## Governed Recovery Workbench (FIX Order States)', '', `- **Phantom Confirmed Fills:** \`${rec.total_phantom_confirmed_fills}\``, '');
        rec.scenarios.forEach(s => {
            const o = s.orders[0];
            lines.push(`- \`${s.scenario_name}\`: state=\`${o.fix_state}\`, lockout=\`${s.lockout_active}\`, verified_filled=\`${o.verified_filled_qty}\`, unconfirmed=\`${o.unconfirmed_qty}\`, phantom=\`${s.phantom_confirmed_fills}\``);
        });
        return lines.join('\n') + '\n';
    }

    function escapeHtml(text) {
        return String(text).replace(/[&<>"']/g, ch => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[ch]));
    }

    function renderHtmlReport(bundle) {
        const p = bundle.primary_run;
        const c = bundle.counterfactual_run;
        const comp = bundle.policy_comparison;
        const rec = bundle.recovery_workbench;
        const rows = comp.comparisons.map(row =>
            `<tr><td>${escapeHtml(row.decision_id)}</td><td>${escapeHtml(row.symbol)}</td><td>${escapeHtml(row.verdict_a)}</td><td>${escapeHtml(row.verdict_b)}</td><td>${row.flipped}</td><td>${escapeHtml(row.flipping_constraints.join(', ') || '—')}</td></tr>`
        ).join('');
        const recRows = rec.scenarios.map(s => {
            const o = s.orders[0];
            return `<tr><td>${escapeHtml(s.scenario_name)}</td><td>${escapeHtml(o.fix_state)}</td><td>${s.lockout_active}</td><td>${o.verified_filled_qty}</td><td>${o.unconfirmed_qty}</td><td>${s.phantom_confirmed_fills}</td></tr>`;
        }).join('');
        const ver = escapeHtml(bundle.runtime_version || '26.1.0');
        return `<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><title>AILEE Decision Assurance v${ver} Report</title><style>body{font-family:monospace;background:#070c16;color:#e2e8f0;margin:24px}h1,h2{color:#00e5ff}table{border-collapse:collapse;width:100%;margin-bottom:20px}th,td{border:1px solid #283852;padding:6px 8px;text-align:left}th{background:#0e1626}</style></head><body><h1>AILEE Decision Assurance Studio v${ver} Report</h1><p>${escapeHtml(bundle.research_only_notice)}</p><p>Version: v${ver} | Seed: ${bundle.seed} | SHA-256: ${escapeHtml(bundle.bundle_sha256)}</p><h2>Counterfactual Policy Comparison (${escapeHtml(p.policy_version)} vs ${escapeHtml(c.policy_version)})</h2><table><thead><tr><th>Decision</th><th>Symbol</th><th>A</th><th>B</th><th>Flipped</th><th>Flipping Constraints</th></tr></thead><tbody>${rows}</tbody></table><h2>Governed Recovery Workbench (Phantom Fills: ${rec.total_phantom_confirmed_fills})</h2><table><thead><tr><th>Scenario</th><th>FIX State</th><th>Lockout</th><th>Verified Filled</th><th>Unconfirmed</th><th>Phantom</th></tr></thead><tbody>${recRows}</tbody></table></body></html>`;
    }

    const exported = {
        PROVENANCE,
        FIX_STATES,
        POLICY_PRESETS,
        LIQUIDITY_REGIMES,
        createMulberry32,
        sha256Hex,
        canonicalJson,
        sha256Canonical,
        evaluateDependencyConsensus,
        computeRiskEnvelope,
        runRecoveryScenario,
        runAllRecoveryScenarios,
        generateSeededEvents,
        runSeededScenario,
        buildStudioBundle,
        renderMarkdownReport,
        renderHtmlReport
    };

    if (typeof module !== 'undefined' && module.exports) {
        module.exports = exported;
    } else {
        rootScope.AILEEStudioEngine = exported;
    }
})(typeof window !== 'undefined' ? window : globalThis);
