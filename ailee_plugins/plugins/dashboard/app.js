/**
 * AILEE FINANCE — DECISION ASSURANCE STUDIO APPLICATION LOGIC
 * Deterministic PRNG: all offline simulation uses seeded Mulberry32
 * and/or exported Python runtime JSON bundles with explicit SIMULATED / MEASURED / UNAVAILABLE provenance.
 */

(function () {
    'use strict';

    const studioEngine = window.AILEEStudioEngine;

    const state = {
        runtimeMode: 'NOMINAL_EXECUTION',
        failClosedStatus: 0,
        metaGovernanceLocked: 0,
        cycleSequenceId: 324902,
        throughputOpsSec: 1592400,
        p50LatencyNs: 84.69,
        p99LatencyNs: 890.12,
        p999LatencyNs: 1420.50,
        allocationScale: 1.000,
        currentMetaResidual: 0.012,
        activeLayerMask: 0x7ffff,

        telemetryProvenance: {
            market_prices: 'SIMULATED',
            pipeline_latency_ns: 'SIMULATED',
            allocation_scale: 'SIMULATED',
            live_broker_execution: 'UNAVAILABLE',
            governance_kernel_verdict: 'SIMULATED'
        },

        activeAssetClassFilter: 'ALL',
        activeLiquidityTierFilter: 'ALL',
        activeVolatilityBandFilter: 'ALL',
        activeGovernanceFlagFilter: 'ALL',
        searchTerm: '',

        activeDevTab: 'sandbox',
        activeVisTab: 'latency',
        activeStudioTab: 'timeline',

        wsConnected: false,
        wsUrl: 'ws://localhost:9002/ailee/finance/runtime',
        autoRunLoop: false,
        autoRunInterval: null,

        faults: {
            wnfsGap: false,
            crisisOverride: false,
            priceShockPct: 0.0,
            liquidityDegraded: false
        },

        // Deterministic seeded PRNG state for interactive cycle steps
        stepRng: studioEngine ? studioEngine.createMulberry32(42) : null,

        studio: {
            seed: 42,
            policyA: 'baseline_v1',
            policyB: 'strict_v2',
            failureProfile: {
                stale_data: false,
                feed_divergence: false,
                liquidity_drop: false,
                delayed_ack: false,
                duplicate_events: false,
                simulated_restart: false,
                wnfs_gap: false,
                crisis_override: false,
                liquidity_regime: 'NORMAL'
            },
            selectedDecisionIdx: 0,
            selectedRecoveryScenario: 'interrupted_submission',
            sourceLabel: 'PREBUNDLED_DETERMINISTIC_FIXTURE',
            sourceProvenance: 'SIMULATED',
            bundle: null
        },

        assets: [
            { symbol: 'SPY', class: 'EQUITIES', price: 512.40, vol: 12.4, depth: 420.5, trust: 'PASS (98.4%)', residual: 0.012, trigger: 'NOMINAL', tier: 'TIER_1', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'QQQ', class: 'EQUITIES', price: 438.10, vol: 16.2, depth: 310.2, trust: 'PASS (97.1%)', residual: 0.015, trigger: 'NOMINAL', tier: 'TIER_1', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'NVDA', class: 'EQUITIES', price: 875.20, vol: 34.8, depth: 180.4, trust: 'PASS (95.0%)', residual: 0.021, trigger: 'NOMINAL', tier: 'TIER_1', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'AAPL', class: 'EQUITIES', price: 172.50, vol: 14.1, depth: 290.0, trust: 'PASS (99.0%)', residual: 0.008, trigger: 'NOMINAL', tier: 'TIER_1', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'EUR/USD', class: 'FX', price: 1.0850, vol: 6.2, depth: 850.0, trust: 'PASS (99.5%)', residual: 0.004, trigger: 'NOMINAL', tier: 'TIER_1', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'USD/JPY', class: 'FX', price: 151.20, vol: 8.5, depth: 720.0, trust: 'PASS (98.9%)', residual: 0.006, trigger: 'NOMINAL', tier: 'TIER_1', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'GBP/USD', class: 'FX', price: 1.2640, vol: 7.8, depth: 540.0, trust: 'PASS (98.2%)', residual: 0.009, trigger: 'NOMINAL', tier: 'TIER_1', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'BTC/USD', class: 'CRYPTO', price: 67450.00, vol: 48.2, depth: 95.4, trust: 'PASS (92.1%)', residual: 0.028, trigger: 'NOMINAL', tier: 'TIER_2', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'ETH/USD', class: 'CRYPTO', price: 3520.00, vol: 52.4, depth: 68.2, trust: 'PASS (91.0%)', residual: 0.031, trigger: 'NOMINAL', tier: 'TIER_2', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'SOL/USD', class: 'CRYPTO', price: 185.30, vol: 68.0, depth: 28.5, trust: 'WARN (84.5%)', residual: 0.042, trigger: 'ADVISORY', tier: 'TIER_2', scale: 0.8, provenance: 'SIMULATED' },
            { symbol: 'XAU/USD', class: 'COMMODITIES', price: 2165.40, vol: 11.2, depth: 380.0, trust: 'PASS (99.1%)', residual: 0.007, trigger: 'NOMINAL', tier: 'TIER_1', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'XAG/USD', class: 'COMMODITIES', price: 24.80, vol: 22.1, depth: 140.0, trust: 'PASS (96.5%)', residual: 0.018, trigger: 'NOMINAL', tier: 'TIER_1', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'CL_OIL', class: 'COMMODITIES', price: 81.20, vol: 28.4, depth: 210.0, trust: 'PASS (95.8%)', residual: 0.019, trigger: 'NOMINAL', tier: 'TIER_1', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'NG_GAS', class: 'COMMODITIES', price: 1.82, vol: 45.0, depth: 42.0, trust: 'PASS (91.4%)', residual: 0.034, trigger: 'ADVISORY', tier: 'TIER_2', scale: 0.85, provenance: 'SIMULATED' },
            { symbol: 'ES_FUT', class: 'DERIVATIVES', price: 5180.25, vol: 13.0, depth: 620.0, trust: 'PASS (99.4%)', residual: 0.005, trigger: 'NOMINAL', tier: 'TIER_1', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'NQ_FUT', class: 'DERIVATIVES', price: 18240.50, vol: 17.5, depth: 480.0, trust: 'PASS (98.0%)', residual: 0.011, trigger: 'NOMINAL', tier: 'TIER_1', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'SPX_OPT_C5200', class: 'DERIVATIVES', price: 24.50, vol: 38.0, depth: 15.2, trust: 'PASS (93.2%)', residual: 0.025, trigger: 'NOMINAL', tier: 'TIER_3', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'SYNTH_AI_BASKET', class: 'SYNTHETICS', price: 1045.80, vol: 32.0, depth: 85.0, trust: 'PASS (94.0%)', residual: 0.022, trigger: 'NOMINAL', tier: 'TIER_2', scale: 1.0, provenance: 'SIMULATED' },
            { symbol: 'SYNTH_USD_CRYPTO', class: 'SYNTHETICS', price: 98.40, vol: 26.5, depth: 110.0, trust: 'PASS (96.1%)', residual: 0.016, trigger: 'NOMINAL', tier: 'TIER_2', scale: 1.0, provenance: 'SIMULATED' }
        ],

        desks: [
            { desk_id: 'DESK_EQUITIES', asset_class: 'EQUITIES', buy_pressure: 0.65, sell_pressure: 0.35, decision_intensity: 0.82, active_orders: 142, risk_level: 0, execution_readiness: 'SIMULATED_ONLY', order_intent: 'ACCUMULATE_BULLISH', liquidity_depth_m: 1241.1 },
            { desk_id: 'DESK_FX', asset_class: 'FX', buy_pressure: 0.52, sell_pressure: 0.48, decision_intensity: 0.91, active_orders: 98, risk_level: 0, execution_readiness: 'SIMULATED_ONLY', order_intent: 'NEUTRAL_HEDGE', liquidity_depth_m: 2110.0 },
            { desk_id: 'DESK_CRYPTO', asset_class: 'CRYPTO', buy_pressure: 0.78, sell_pressure: 0.22, decision_intensity: 0.95, active_orders: 215, risk_level: 1, execution_readiness: 'SIMULATED_ONLY', order_intent: 'MOMENTUM_BREAKOUT', liquidity_depth_m: 192.1 },
            { desk_id: 'DESK_COMMODITIES', asset_class: 'COMMODITIES', buy_pressure: 0.45, sell_pressure: 0.55, decision_intensity: 0.74, active_orders: 64, risk_level: 0, execution_readiness: 'SIMULATED_ONLY', order_intent: 'TACTICAL_REBALANCE', liquidity_depth_m: 732.0 },
            { desk_id: 'DESK_DERIVATIVES', asset_class: 'DERIVATIVES', buy_pressure: 0.60, sell_pressure: 0.40, decision_intensity: 0.88, active_orders: 110, risk_level: 0, execution_readiness: 'SIMULATED_ONLY', order_intent: 'DELTA_NEUTRAL_SPREAD', liquidity_depth_m: 1115.2 },
            { desk_id: 'DESK_SYNTHETICS', asset_class: 'SYNTHETICS', buy_pressure: 0.58, sell_pressure: 0.42, decision_intensity: 0.79, active_orders: 45, risk_level: 0, execution_readiness: 'SIMULATED_ONLY', order_intent: 'INDEX_ARBITRAGE', liquidity_depth_m: 195.0 }
        ],

        layers: [
            { num: 1, name: 'L1: Hardware Ingress Parsing', status: 'ACTIVE', state: 'OK' },
            { num: 2, name: 'L2: WNFS Lock-Free Ingestion', status: 'ACTIVE', state: 'OK' },
            { num: 3, name: 'L3: Stream Gap & Corruption', status: 'ACTIVE', state: 'OK' },
            { num: 4, name: 'L4: Multi-Clone Wave Consensus', status: 'ACTIVE', state: 'OK' },
            { num: 5, name: 'L5: HF-AT Delta-V Impulse Engine', status: 'ACTIVE', state: 'OK' },
            { num: 6, name: 'L6: Controlled Bullish Bias', status: 'ACTIVE', state: 'OK' },
            { num: 7, name: 'L7: Intraday Volume Advisory', status: 'ACTIVE', state: 'OK' },
            { num: 8, name: 'L8: Cross-Asset Arbitration', status: 'ACTIVE', state: 'OK' },
            { num: 9, name: 'L9: Deterministic Routing', status: 'ACTIVE', state: 'OK' },
            { num: 10, name: 'L10: Multi-Gov Reconciliation', status: 'ACTIVE', state: 'OK' },
            { num: 11, name: 'L11: Portfolio-Wide Constraints', status: 'ACTIVE', state: 'OK' },
            { num: 12, name: 'L12: Temporal Consistency Guard', status: 'ACTIVE', state: 'OK' },
            { num: 13, name: 'L13: Stress-Regime Override', status: 'ACTIVE', state: 'OK' },
            { num: 14, name: 'L14: Meta-Governance Lock', status: 'ACTIVE', state: 'OK' },
            { num: 15, name: 'L15: Deformable Membrane', status: 'ACTIVE', state: 'OK' },
            { num: 16, name: 'L16: Anomaly Detection Layer', status: 'ACTIVE', state: 'OK' },
            { num: 17, name: 'L17: Real-Time Chart Intel', status: 'ACTIVE', state: 'OK' },
            { num: 18, name: 'L18: Spire Integration Interface', status: 'ACTIVE', state: 'OK' },
            { num: 19, name: 'L19: Unified Master Orchestrator', status: 'ACTIVE', state: 'OK' }
        ],

        abiStructs: {
            UnifiedRuntimeState: `// C++ Struct Definition (alignas(64))
struct alignas(64) UnifiedRuntimeState {
    uint64_t cycle_sequence_id;
    uint64_t timestamp_ns;
    uint32_t active_layer_mask;
    float    p50_latency_ns;
    float    p99_latency_ns;
    float    p99_9_latency_ns;
    float    allocation_scale;
    uint32_t fail_closed_status;
    uint32_t meta_governance_locked;
    uint8_t  padding[20];
};`,
            MetaGovernanceState: `// C++ Struct Definition (alignas(64))
struct alignas(64) MetaGovernanceState {
    uint64_t cycle_sequence_id;
    float    residual_sum;
    float    temporal_consistency_score;
    uint32_t remaining_violations;
    uint32_t lock_state;
    uint32_t governor_mask;
    float    confidence_residual;
    uint8_t  padding[32];
};`,
            WNFSFrame: `// C++ Struct Definition (alignas(64))
struct alignas(64) WNFSFrame {
    uint64_t frame_sequence_id;
    uint64_t timestamp_ns;
    float    bid_price;
    float    ask_price;
    float    volume;
    uint32_t channel_id;
    uint32_t clone_status_mask;
    uint32_t gap_detected;
    uint8_t  padding[24];
};`,
            VolumeState: `// C++ Struct Definition (alignas(64))
struct alignas(64) VolumeState {
    float    smoothed_volume;
    float    vwap_deviation;
    float    volume_anomaly_ratio;
    float    oversold_score;
    float    delta_v_impulse;
    uint32_t contrarian_signal;
    float    bullish_weight_scale;
    uint8_t  padding[36];
};`,
            StressOverrideRules: `// C++ Struct Definition (alignas(64))
struct alignas(64) StressOverrideRules {
    float    volatility_threshold;
    float    drawdown_threshold;
    float    crash_dampening_scale;
    uint32_t exposure_freeze_flag;
    uint32_t fallback_compression;
    uint8_t  padding[44];
};`
        }
    };

    const dom = {
        runtimeModeBadge: document.getElementById('runtimeModeBadge'),
        failClosedBadge: document.getElementById('failClosedBadge'),
        metaGovBadge: document.getElementById('metaGovBadge'),
        headerLatencyVal: document.getElementById('headerLatencyVal'),
        headerThroughputVal: document.getElementById('headerThroughputVal'),
        headerAllocVal: document.getElementById('headerAllocVal'),
        headerLatencyProv: document.getElementById('headerLatencyProv'),
        headerThroughputProv: document.getElementById('headerThroughputProv'),
        headerAllocProv: document.getElementById('headerAllocProv'),
        headerBrokerProv: document.getElementById('headerBrokerProv'),
        headerBrokerVal: document.getElementById('headerBrokerVal'),
        systemClock: document.getElementById('systemClock'),
        streamToggleBtn: document.getElementById('streamToggleBtn'),

        // Studio Controls
        studioSeedInput: document.getElementById('studioSeedInput'),
        studioPolicyASelect: document.getElementById('studioPolicyASelect'),
        studioPolicyBSelect: document.getElementById('studioPolicyBSelect'),
        studioLiquidityRegimeSelect: document.getElementById('studioLiquidityRegimeSelect'),
        toggleStaleData: document.getElementById('toggleStaleData'),
        toggleFeedDivergence: document.getElementById('toggleFeedDivergence'),
        toggleLiquidityDrop: document.getElementById('toggleLiquidityDrop'),
        toggleDelayedAck: document.getElementById('toggleDelayedAck'),
        toggleDuplicateEvents: document.getElementById('toggleDuplicateEvents'),
        toggleSimulatedRestart: document.getElementById('toggleSimulatedRestart'),
        toggleWnfsGap: document.getElementById('toggleWnfsGap'),
        toggleCrisisOverride: document.getElementById('toggleCrisisOverride'),
        btnReplayScenario: document.getElementById('btnReplayScenario'),
        studioSourceBadge: document.getElementById('studioSourceBadge'),
        runtimeBundleFileInput: document.getElementById('runtimeBundleFileInput'),
        btnLoadRuntimeBundle: document.getElementById('btnLoadRuntimeBundle'),
        btnExportBundleJson: document.getElementById('btnExportBundleJson'),
        btnExportReportMd: document.getElementById('btnExportReportMd'),
        btnExportReportHtml: document.getElementById('btnExportReportHtml'),

        // Studio Tabs & Views
        studioTabButtons: document.querySelectorAll('#studioTabs .tab-btn[data-studiotab]'),
        studioTabContents: document.querySelectorAll('.studio-tab-content'),
        btnPrevDecision: document.getElementById('btnPrevDecision'),
        btnNextDecision: document.getElementById('btnNextDecision'),
        decisionTimelineTrack: document.getElementById('decisionTimelineTrack'),
        flightChainStatusBadge: document.getElementById('flightChainStatusBadge'),
        flightRecordInspector: document.getElementById('flightRecordInspector'),
        counterfactualSummaryBar: document.getElementById('counterfactualSummaryBar'),
        cfPolicyAHeader: document.getElementById('cfPolicyAHeader'),
        cfPolicyBHeader: document.getElementById('cfPolicyBHeader'),
        counterfactualMatrixBody: document.getElementById('counterfactualMatrixBody'),
        consensusSummaryBar: document.getElementById('consensusSummaryBar'),
        consensusMatrixBody: document.getElementById('consensusMatrixBody'),
        envelopeAlertBanner: document.getElementById('envelopeAlertBanner'),
        envelopeDetailGrid: document.getElementById('envelopeDetailGrid'),
        recoveryScenarioBtns: document.querySelectorAll('.recovery-scen-btn'),
        recoveryInvariantBadge: document.getElementById('recoveryInvariantBadge'),
        recoveryWorkbenchBody: document.getElementById('recoveryWorkbenchBody'),

        // Filters & Matrix
        assetClassFilterGroup: document.getElementById('assetClassFilterGroup'),
        assetSearchInput: document.getElementById('assetSearchInput'),
        liquidityTierFilter: document.getElementById('liquidityTierFilter'),
        volatilityBandFilter: document.getElementById('volatilityBandFilter'),
        governanceFlagFilter: document.getElementById('governanceFlagFilter'),
        assetMatrixBody: document.getElementById('assetMatrixBody'),
        assetMatrixProv: document.getElementById('assetMatrixProv'),

        // Dev Lab
        tabButtons: document.querySelectorAll('.dev-lab-panel .tab-btn[data-tab]'),
        tabContents: document.querySelectorAll('.dev-lab-panel .tab-content'),
        abiStructSelect: document.getElementById('abiStructSelect'),
        abiStructDefinition: document.getElementById('abiStructDefinition'),
        runtimeCallPreview: document.getElementById('runtimeCallPreview'),
        deterministicTraceLog: document.getElementById('deterministicTraceLog'),
        btnClearTrace: document.getElementById('btnClearTrace'),
        btnInjectSequenceGap: document.getElementById('btnInjectSequenceGap'),
        btnInjectStressOverride: document.getElementById('btnInjectStressOverride'),
        btnInjectPriceShockUp: document.getElementById('btnInjectPriceShockUp'),
        btnInjectPriceShockDown: document.getElementById('btnInjectPriceShockDown'),
        btnInjectLiquidityDrop: document.getElementById('btnInjectLiquidityDrop'),
        btnResetNominal: document.getElementById('btnResetNominal'),
        btnRunSingleCycle: document.getElementById('btnRunSingleCycle'),
        btnRunBatchCycles: document.getElementById('btnRunBatchCycles'),
        btnToggleLoop: document.getElementById('btnToggleLoop'),

        // Visuals & Health
        visTabButtons: document.querySelectorAll('.visual-panel .tab-btn[data-vistab]'),
        visCanvases: document.querySelectorAll('.vis-canvas'),
        visProvBadge: document.getElementById('visProvBadge'),
        bullishnessModeSelect: document.getElementById('bullishnessModeSelect'),
        bullishnessModeBadge: document.getElementById('bullishnessModeBadge'),
        deskMatrixBody: document.getElementById('deskMatrixBody'),
        deskMatrixProv: document.getElementById('deskMatrixProv'),
        layerStackGrid: document.getElementById('layerStackGrid'),
        layerActiveCount: document.getElementById('layerActiveCount'),
        wnfsHealthVal: document.getElementById('wnfsHealthVal'),
        wnfsHealthSub: document.getElementById('wnfsHealthSub'),
        stressStateVal: document.getElementById('stressStateVal'),
        stressStateSub: document.getElementById('stressStateSub'),
        metaLockVal: document.getElementById('metaLockVal'),
        metaLockSub: document.getElementById('metaLockSub'),
        hftEngineVal: document.getElementById('hftEngineVal'),
        hftEngineSub: document.getElementById('hftEngineSub'),
        tickerTrack: document.getElementById('tickerTrack'),
        wsServerStatus: document.getElementById('wsServerStatus'),
        auditFileStatus: document.getElementById('auditFileStatus')
    };

    function escapeHtml(text) {
        return String(text === undefined || text === null ? '' : text)
            .replace(/[&<>"']/g, ch => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[ch]));
    }

    function setProvPill(el, prov) {
        if (!el) return;
        const clean = (prov === 'MEASURED' || prov === 'UNAVAILABLE') ? prov : 'SIMULATED';
        el.textContent = clean;
        el.className = `prov-pill prov-${clean.toLowerCase()}`;
    }

    function updateClock() {
        const now = new Date();
        const iso = now.toISOString().replace('T', ' ').replace('Z', ' UTC');
        if (dom.systemClock) dom.systemClock.textContent = iso.substring(11);
    }

    function logTrace(msg, type = 'info') {
        if (!dom.deterministicTraceLog) return;
        const line = document.createElement('div');
        line.className = `trace-line ${type}`;
        const ts = new Date().toISOString().substring(11, 23);
        line.textContent = `[${ts}] [CYC:${state.cycleSequenceId}] ${msg}`;
        dom.deterministicTraceLog.appendChild(line);
        dom.deterministicTraceLog.scrollTop = dom.deterministicTraceLog.scrollHeight;
    }

    function nextDeterministicFloat() {
        if (!state.stepRng) {
            state.stepRng = studioEngine.createMulberry32(state.studio.seed);
        }
        return state.stepRng.nextFloat();
    }

    function syncFailureProfileFromUI() {
        state.studio.seed = Math.max(0, parseInt(dom.studioSeedInput ? dom.studioSeedInput.value : '42', 10) || 42);
        state.studio.policyA = dom.studioPolicyASelect ? dom.studioPolicyASelect.value : 'baseline_v1';
        state.studio.policyB = dom.studioPolicyBSelect ? dom.studioPolicyBSelect.value : 'strict_v2';
        state.studio.failureProfile = {
            stale_data: Boolean(dom.toggleStaleData && dom.toggleStaleData.checked),
            feed_divergence: Boolean(dom.toggleFeedDivergence && dom.toggleFeedDivergence.checked),
            liquidity_drop: Boolean(dom.toggleLiquidityDrop && dom.toggleLiquidityDrop.checked),
            delayed_ack: Boolean(dom.toggleDelayedAck && dom.toggleDelayedAck.checked),
            duplicate_events: Boolean(dom.toggleDuplicateEvents && dom.toggleDuplicateEvents.checked),
            simulated_restart: Boolean(dom.toggleSimulatedRestart && dom.toggleSimulatedRestart.checked),
            wnfs_gap: Boolean(dom.toggleWnfsGap && dom.toggleWnfsGap.checked),
            crisis_override: Boolean(dom.toggleCrisisOverride && dom.toggleCrisisOverride.checked),
            liquidity_regime: dom.studioLiquidityRegimeSelect ? dom.studioLiquidityRegimeSelect.value : 'NORMAL'
        };
        state.faults.wnfsGap = state.studio.failureProfile.wnfs_gap;
        state.faults.crisisOverride = state.studio.failureProfile.crisis_override;
        state.faults.liquidityDegraded = state.studio.failureProfile.liquidity_drop;
    }

    function syncUIFromBundle(bundle, sourceLabel, provenanceTag) {
        state.studio.bundle = bundle;
        state.studio.sourceLabel = sourceLabel;
        state.studio.sourceProvenance = provenanceTag;

        const decisions = bundle.primary_run.decisions || [];
        if (state.studio.selectedDecisionIdx >= decisions.length) {
            state.studio.selectedDecisionIdx = 0;
        }
        const selected = decisions[state.studio.selectedDecisionIdx];
        if (selected && selected.market_snapshot) {
            const lat = selected.market_snapshot.simulated_latency || {};
            if (typeof lat.p50_ns === 'number') state.p50LatencyNs = lat.p50_ns;
            if (typeof lat.p99_ns === 'number') {
                state.p99LatencyNs = lat.p99_ns;
                state.p999LatencyNs = Math.round(lat.p99_ns * 1.60 * 100) / 100;
            }
            if (typeof lat.throughput_ops_sec === 'number') state.throughputOpsSec = lat.throughput_ops_sec;
            if (typeof selected.market_snapshot.meta_residual_sum === 'number') {
                state.currentMetaResidual = selected.market_snapshot.meta_residual_sum;
            }
            state.telemetryProvenance.liquidity_and_spread = selected.market_snapshot.liquidity_depth_m === null ? 'UNAVAILABLE' : 'SIMULATED';
        }

        if (dom.studioSourceBadge) {
            dom.studioSourceBadge.textContent = `SOURCE: ${sourceLabel} [${provenanceTag}]`;
            dom.studioSourceBadge.className = `prov-pill prov-${provenanceTag.toLowerCase()}`;
        }

        renderStudioAll();
        renderHeader();
        renderAssetMatrix();
        renderLayerStack();
        renderSubsystemHealth();
        renderRuntimeCallPreview();
        renderTicker();
        if (window.AILEEV17_WebGL && window.AILEEV17_WebGL.updateData) {
            window.AILEEV17_WebGL.updateData(state);
        }
    }

    function replaySeededStudio() {
        syncFailureProfileFromUI();
        state.stepRng = studioEngine.createMulberry32(state.studio.seed);
        const bundle = studioEngine.buildStudioBundle(
            state.studio.seed,
            state.studio.failureProfile,
            state.studio.policyA,
            state.studio.policyB
        );
        syncUIFromBundle(bundle, `SEEDED_REPLAY(${state.studio.seed})`, 'SIMULATED');
        stepExecutionCycle(1);
        logTrace(`Replayed seeded scenario seed=${state.studio.seed} (${state.studio.policyA} vs ${state.studio.policyB})`, 'info');
    }

    function stepExecutionCycle(count = 1) {
        for (let c = 0; c < count; c++) {
            state.cycleSequenceId++;

            // Deterministic asset evolution driven by seeded Mulberry32
            state.assets.forEach(a => {
                const u = nextDeterministicFloat();
                const jitter = (u - 0.48) * (a.vol / 100.0) * (a.price * 0.01);
                if (state.faults.priceShockPct !== 0.0) {
                    a.price *= (1.0 + state.faults.priceShockPct);
                }
                a.price += jitter;
                if (a.price <= 0.01) a.price = 0.01;

                if (state.faults.liquidityDegraded) {
                    a.depth = Math.max(1.0, a.depth * 0.7);
                }
            });

            state.faults.priceShockPct = 0.0;

            if (state.faults.wnfsGap || state.faults.crisisOverride) {
                state.runtimeMode = 'STRESS_OVERRIDE';
                state.allocationScale = 0.10;
                state.currentMetaResidual = 0.082;
                if (state.faults.crisisOverride) {
                    state.metaGovernanceLocked = 1;
                    state.runtimeMode = 'META_LOCKED';
                    state.allocationScale = 0.00;
                    state.currentMetaResidual = 0.142;
                }
            } else {
                state.runtimeMode = 'NOMINAL_EXECUTION';
                state.metaGovernanceLocked = 0;
                state.allocationScale = 1.000;
                state.currentMetaResidual = 0.012;
            }

            if (!state.wsConnected) {
                const u1 = nextDeterministicFloat();
                const u2 = nextDeterministicFloat();
                const u3 = nextDeterministicFloat();
                if (state.runtimeMode === 'NOMINAL_EXECUTION') {
                    state.p50LatencyNs = 80.0 + u1 * 8.0;
                    state.p99LatencyNs = 850.0 + u2 * 80.0;
                    state.p999LatencyNs = state.p99LatencyNs * (1.55 + u3 * 0.15);
                    state.throughputOpsSec = 1580000 + Math.floor(u3 * 30000);
                } else {
                    state.p50LatencyNs = 140.0 + u1 * 20.0;
                    state.p99LatencyNs = 1450.0 + u2 * 120.0;
                    state.p999LatencyNs = state.p99LatencyNs * (1.55 + u3 * 0.15);
                    state.throughputOpsSec = 950000 + Math.floor(u3 * 20000);
                }
            }
        }

        renderHeader();
        renderAssetMatrix();
        renderLayerStack();
        renderSubsystemHealth();
        renderRuntimeCallPreview();
        renderTicker();

        if (window.AILEEV17_WebGL && window.AILEEV17_WebGL.updateData) {
            window.AILEEV17_WebGL.updateData(state);
        }
    }

    function renderStudioAll() {
        if (!state.studio.bundle) return;
        renderTimelineAndFlightRecorder();
        renderCounterfactualLab();
        renderDependencyConsensus();
        renderRiskEnvelopes();
        renderRecoveryWorkbench();
    }

    function renderTimelineAndFlightRecorder() {
        const bundle = state.studio.bundle;
        const primary = bundle.primary_run;
        const decisions = primary.decisions || [];
        if (!decisions.length) return;

        if (dom.decisionTimelineTrack) {
            dom.decisionTimelineTrack.innerHTML = decisions.map((d, idx) => `
                <button class="timeline-step-btn ${idx === state.studio.selectedDecisionIdx ? 'active' : ''}" data-idx="${idx}">
                    <span class="verdict-dot ${escapeHtml(d.governance_verdict)}"></span>
                    <span>${escapeHtml(d.decision_id)} (${escapeHtml(d.symbol)})</span>
                </button>
            `).join('');
            dom.decisionTimelineTrack.querySelectorAll('.timeline-step-btn').forEach(btn => {
                btn.addEventListener('click', () => {
                    state.studio.selectedDecisionIdx = parseInt(btn.getAttribute('data-idx'), 10) || 0;
                    renderStudioAll();
                });
            });
        }

        if (dom.flightChainStatusBadge) {
            dom.flightChainStatusBadge.textContent = primary.chain_verified ? 'SHA-256 CHAIN VERIFIED' : 'CHAIN INTEGRITY FAILURE';
            dom.flightChainStatusBadge.className = primary.chain_verified ? 'badge badge-ok' : 'badge badge-stress';
        }

        const dec = decisions[state.studio.selectedDecisionIdx] || decisions[0];
        const provBadges = Object.entries(dec.telemetry_provenance || {}).map(([k, v]) =>
            `<div><span class="kv-key">${escapeHtml(k)}:</span> <span class="prov-pill prov-${escapeHtml(v.toLowerCase())}">${escapeHtml(v)}</span></div>`
        ).join('');

        const freshnessRows = Object.entries(dec.source_freshness || {}).map(([k, v]) => `
            <tr>
                <td>${escapeHtml(k)}</td>
                <td>${Number(v.age_ms).toFixed(1)} ms</td>
                <td>${Number(v.max_allowed_age_ms).toFixed(0)} ms</td>
                <td><span class="badge ${v.stale ? 'badge-deny' : 'badge-ok'}">${escapeHtml(v.status)}</span></td>
                <td><span class="prov-pill prov-${escapeHtml((v.provenance || 'SIMULATED').toLowerCase())}">${escapeHtml(v.provenance || 'SIMULATED')}</span></td>
            </tr>
        `).join('');

        const constraintItems = (dec.binding_constraints || []).length
            ? dec.binding_constraints.map(c => `
                <div class="constraint-item ${escapeHtml(c.severity)}">
                    <strong>[${escapeHtml(c.severity)}] ${escapeHtml(c.constraint_id)}</strong><br>
                    <span>${escapeHtml(c.detail)}</span>
                </div>
            `).join('')
            : '<div class="badge badge-ok">NO BINDING CONSTRAINT BREACHES</div>';

        const uncItems = (dec.unresolved_uncertainties || []).length
            ? dec.unresolved_uncertainties.map(u => `<span class="badge badge-warn" style="margin:2px;">${escapeHtml(u)}</span>`).join(' ')
            : '<span class="badge badge-ok">NONE</span>';

        if (dom.flightRecordInspector) {
            dom.flightRecordInspector.innerHTML = `
                <div class="studio-card">
                    <h4>CANONICAL DECISION FLIGHT RECORD (${escapeHtml(dec.policy_version)})</h4>
                    <div class="kv-grid">
                        <span class="kv-key">decision_id</span><span class="kv-val">${escapeHtml(dec.decision_id)} (${escapeHtml(dec.symbol)})</span>
                        <span class="kv-key">seed / epoch</span><span class="kv-val">${dec.seed} / ${dec.timestamp_epoch}</span>
                        <span class="kv-key">governance_verdict</span><span class="kv-val"><span class="badge badge-${escapeHtml(dec.governance_verdict.toLowerCase())}">${escapeHtml(dec.governance_verdict)}</span></span>
                        <span class="kv-key">inputs_digest</span><span class="kv-val">${escapeHtml(dec.inputs_digest)}</span>
                        <span class="kv-key">prev_record_hash</span><span class="kv-val">${escapeHtml(dec.previous_record_hash)}</span>
                        <span class="kv-key">record_hash</span><span class="kv-val" style="color:var(--accent-cyan);">${escapeHtml(dec.record_hash)}</span>
                    </div>
                    <h4 style="margin-top:8px;">TELEMETRY PROVENANCE</h4>
                    <div style="display:grid; grid-template-columns:1fr 1fr; gap:4px;">${provBadges}</div>
                </div>
                <div class="studio-card">
                    <h4>BINDING CONSTRAINTS &amp; UNRESOLVED UNCERTAINTIES</h4>
                    ${constraintItems}
                    <div style="margin:6px 0;"><strong>Uncertainties:</strong> ${uncItems}</div>
                    <h4 style="margin-top:6px;">SOURCE FRESHNESS</h4>
                    <table class="data-table">
                        <thead><tr><th>SOURCE</th><th>AGE</th><th>MAX</th><th>STATE</th><th>PROV</th></tr></thead>
                        <tbody>${freshnessRows}</tbody>
                    </table>
                </div>
            `;
        }
    }

    function renderCounterfactualLab() {
        const comp = state.studio.bundle.policy_comparison;
        if (!comp) return;

        if (dom.cfPolicyAHeader) dom.cfPolicyAHeader.textContent = comp.policy_a.policy_version;
        if (dom.cfPolicyBHeader) dom.cfPolicyBHeader.textContent = comp.policy_b.policy_version;

        if (dom.counterfactualSummaryBar) {
            dom.counterfactualSummaryBar.innerHTML = `
                <span class="badge badge-nominal">SEED: ${comp.policy_a ? state.studio.bundle.seed : 42}</span>
                <span class="badge ${comp.flip_count > 0 ? 'badge-warn' : 'badge-ok'}">OUTCOME FLIPS: ${comp.flip_count} / ${comp.comparisons.length}</span>
                <span class="prov-pill prov-simulated">COUNTERFACTUAL REPLAY [SIMULATED INPUTS]</span>
                <span style="color:var(--text-muted); font-family:var(--font-mono); font-size:9.5px;">Identical inputs_digest verified side-by-side under ${escapeHtml(comp.policy_a.policy_version)} vs ${escapeHtml(comp.policy_b.policy_version)}</span>
            `;
        }

        if (dom.counterfactualMatrixBody) {
            dom.counterfactualMatrixBody.innerHTML = comp.comparisons.map(row => {
                const envA = row.envelope_status_a === 'INSUFFICIENT_EVIDENCE'
                    ? 'INSUFFICIENT_EVIDENCE'
                    : `[${row.envelope_a[0].toFixed(3)}, ${row.envelope_a[1].toFixed(3)}]`;
                const envB = row.envelope_status_b === 'INSUFFICIENT_EVIDENCE'
                    ? 'INSUFFICIENT_EVIDENCE'
                    : `[${row.envelope_b[0].toFixed(3)}, ${row.envelope_b[1].toFixed(3)}]`;
                const flips = row.flipping_constraints.length ? row.flipping_constraints.join(', ') : '—';
                return `
                    <tr class="${row.flipped ? 'flip-row' : ''}">
                        <td class="sym-col">${escapeHtml(row.decision_id)}</td>
                        <td>${escapeHtml(row.symbol)}</td>
                        <td style="color:var(--text-muted);">${escapeHtml(row.inputs_digest.slice(0, 12))}…</td>
                        <td><span class="badge badge-${escapeHtml(row.verdict_a.toLowerCase())}">${escapeHtml(row.verdict_a)}</span></td>
                        <td><span class="badge badge-${escapeHtml(row.verdict_b.toLowerCase())}">${escapeHtml(row.verdict_b)}</span></td>
                        <td>${row.flipped ? '<span class="badge badge-warn">FLIPPED</span>' : '<span class="badge badge-ok">SAME</span>'}</td>
                        <td style="white-space:normal; max-width:260px;">${escapeHtml(flips)}</td>
                        <td>${escapeHtml(envA)}</td>
                        <td>${escapeHtml(envB)}</td>
                    </tr>
                `;
            }).join('');
        }
    }

    function renderDependencyConsensus() {
        const dec = state.studio.bundle.primary_run.decisions[state.studio.selectedDecisionIdx];
        if (!dec || !dec.consensus) return;
        const c = dec.consensus;

        if (dom.consensusSummaryBar) {
            const flagHtml = c.common_mode_risk_flags.length
                ? c.common_mode_risk_flags.map(f => `<span class="badge badge-warn">${escapeHtml(f)}</span>`).join(' ')
                : '<span class="badge badge-ok">INDEPENDENT TOPOLOGY VERIFIED</span>';
            dom.consensusSummaryBar.innerHTML = `
                <span class="badge badge-nominal">${escapeHtml(dec.decision_id)} (${escapeHtml(dec.symbol)})</span>
                <span class="badge badge-ok">RAW AGREED: ${c.raw_models_agreed} / ${c.raw_total_models}</span>
                <span class="badge ${c.effective_confirmations < c.raw_models_agreed - 0.15 ? 'badge-warn' : 'badge-ok'}">EFFECTIVE CONFIRMATIONS: ${c.effective_confirmations.toFixed(2)}</span>
                <span class="badge badge-nominal">INDEPENDENCE RATIO: ${(c.independence_ratio * 100).toFixed(0)}%</span>
                ${flagHtml}
            `;
        }

        if (dom.consensusMatrixBody) {
            dom.consensusMatrixBody.innerHTML = (c.participants || []).map(p => {
                const sharedProv = Boolean(c.shared_data_providers && c.shared_data_providers[p.data_provider]);
                const sharedAnc = Boolean(c.shared_model_ancestries && c.shared_model_ancestries[p.model_ancestry]);
                const sharedZone = Boolean(c.shared_infra_zones && c.shared_infra_zones[p.infrastructure_zone]);
                const sharedTags = [];
                if (sharedProv) sharedTags.push('SHARED_PROVIDER');
                if (sharedAnc) sharedTags.push('SHARED_ANCESTRY');
                if (sharedZone) sharedTags.push('SHARED_ZONE');
                return `
                    <tr class="${sharedTags.length ? 'common-mode-row' : ''}">
                        <td class="sym-col">Model #${escapeHtml(p.model_id)}</td>
                        <td>${Number(p.value).toFixed(5)}</td>
                        <td>${(Number(p.confidence) * 100).toFixed(1)}%</td>
                        <td>${escapeHtml(p.data_provider)}</td>
                        <td>${escapeHtml(p.model_ancestry)}</td>
                        <td>${escapeHtml(p.infrastructure_zone)}</td>
                        <td>${Number(p.source_age_ms).toFixed(1)} ms</td>
                        <td>${sharedTags.length ? `<span class="badge badge-warn">${escapeHtml(sharedTags.join(' + '))}</span>` : '<span class="badge badge-ok">INDEPENDENT</span>'}</td>
                    </tr>
                `;
            }).join('');
        }
    }

    function renderRiskEnvelopes() {
        const decisions = state.studio.bundle.primary_run.decisions || [];
        const selected = decisions[state.studio.selectedDecisionIdx];
        if (!selected) return;
        const env = selected.risk_envelope;

        if (dom.envelopeAlertBanner) {
            if (env.status === 'INSUFFICIENT_EVIDENCE') {
                dom.envelopeAlertBanner.innerHTML = `
                    <span class="badge badge-deny">INSUFFICIENT_EVIDENCE — FAIL-CLOSED [0.000, 0.000]</span>
                    <span style="color:var(--accent-crimson); font-family:var(--font-mono); font-size:10px;">
                        ${escapeHtml((env.insufficiency_reasons || []).join(' | '))}
                    </span>
                `;
            } else {
                dom.envelopeAlertBanner.innerHTML = `
                    <span class="badge badge-ok">BOUNDED ENVELOPE [${env.min_exposure.toFixed(3)}, ${env.max_exposure.toFixed(3)}]</span>
                    <span class="badge badge-nominal">NOMINAL: ${Number(env.nominal_exposure).toFixed(3)}</span>
                    <span class="badge badge-nominal">UNCERTAINTY WIDTH: ${env.envelope_width.toFixed(3)}</span>
                    <span class="prov-pill prov-simulated">EXPOSURE BOUNDS [SIMULATED]</span>
                `;
            }
        }

        if (dom.envelopeDetailGrid) {
            const allRows = decisions.map(d => {
                const e = d.risk_envelope;
                const bar = e.status === 'INSUFFICIENT_EVIDENCE'
                    ? '<span class="badge badge-deny">INSUFFICIENT_EVIDENCE [0.000, 0.000]</span>'
                    : `<div class="envelope-bar-track"><div class="envelope-bar-fill" style="left:${(e.min_exposure * 100).toFixed(1)}%; width:${Math.max(2, (e.envelope_width * 100)).toFixed(1)}%;"></div></div>`;
                return `
                    <tr>
                        <td class="sym-col">${escapeHtml(d.decision_id)}</td>
                        <td>${escapeHtml(d.symbol)}</td>
                        <td>${e.status === 'INSUFFICIENT_EVIDENCE' ? 'INSUFFICIENT' : `[${e.min_exposure.toFixed(3)}, ${e.max_exposure.toFixed(3)}]`}</td>
                        <td style="min-width:130px;">${bar}</td>
                    </tr>
                `;
            }).join('');

            const stateRows = (env.admissible_states || []).length
                ? env.admissible_states.map(s => `
                    <tr>
                        <td>${escapeHtml(s.state_name)}</td>
                        <td>$${Number(s.adjusted_depth_m).toFixed(1)}M</td>
                        <td>${Number(s.adjusted_spread_bps).toFixed(1)} bps</td>
                        <td>${Number(s.adjusted_volatility_pct).toFixed(1)}%</td>
                        <td style="color:var(--accent-cyan); font-weight:700;">${Number(s.admissible_exposure).toFixed(4)}</td>
                    </tr>
                `).join('')
                : '<tr><td colspan="5"><span class="badge badge-deny">NO ADMISSIBLE EXPOSURE STATES — FAIL-CLOSED 0.000</span></td></tr>';

            dom.envelopeDetailGrid.innerHTML = `
                <div class="studio-card">
                    <h4>ALL SEEDED DECISIONS — EXPOSURE ENVELOPES</h4>
                    <table class="data-table">
                        <thead><tr><th>DECISION</th><th>SYMBOL</th><th>BOUNDS</th><th>RANGE [0..1]</th></tr></thead>
                        <tbody>${allRows}</tbody>
                    </table>
                </div>
                <div class="studio-card">
                    <h4>ADMISSIBLE MARKET/EXECUTION STATES — ${escapeHtml(selected.decision_id)}</h4>
                    <table class="data-table">
                        <thead><tr><th>STATE</th><th>DEPTH</th><th>SPREAD</th><th>VOL</th><th>EXPOSURE</th></tr></thead>
                        <tbody>${stateRows}</tbody>
                    </table>
                </div>
            `;
        }
    }

    function renderRecoveryWorkbench() {
        const recSuite = state.studio.bundle.recovery_workbench;
        if (!recSuite || !recSuite.scenarios) return;

        const scen = recSuite.scenarios.find(s => s.scenario_name === state.studio.selectedRecoveryScenario) || recSuite.scenarios[0];

        if (dom.recoveryInvariantBadge) {
            const ok = recSuite.total_phantom_confirmed_fills === 0 && recSuite.all_invariants_verified;
            dom.recoveryInvariantBadge.textContent = `${recSuite.total_phantom_confirmed_fills} PHANTOM CONFIRMED FILLS • ${recSuite.total_duplicate_events_blocked} DUPLICATES BLOCKED • FAIL-CLOSED VERIFIED`;
            dom.recoveryInvariantBadge.className = ok ? 'badge badge-ok' : 'badge badge-deny';
        }

        if (dom.recoveryWorkbenchBody && scen) {
            const orderRows = (scen.orders || []).map(o => `
                <tr>
                    <td class="sym-col">${escapeHtml(o.client_ref)}</td>
                    <td>${escapeHtml(o.symbol)}</td>
                    <td>${o.order_qty}</td>
                    <td><span class="badge ${o.fix_state === 'UNCONFIRMED_QUARANTINE' ? 'badge-deny' : (o.fix_state === 'CANCELED' ? 'badge-warn' : 'badge-ok')}">${escapeHtml(o.fix_state)}</span></td>
                    <td>${o.verified_filled_qty}</td>
                    <td style="color:${o.unconfirmed_qty > 0 ? 'var(--accent-crimson)' : 'var(--accent-green)'};">${o.unconfirmed_qty}</td>
                    <td>${o.confirmed_as_filled}</td>
                </tr>
            `).join('');

            const timelineRows = (scen.timeline || []).map(ev => `
                <tr>
                    <td>#${ev.step}</td>
                    <td>${escapeHtml(ev.event_type)}</td>
                    <td><span class="badge ${ev.fix_state === 'UNCONFIRMED_QUARANTINE' ? 'badge-deny' : 'badge-nominal'}">${escapeHtml(ev.fix_state)}</span></td>
                    <td>${ev.lockout_active ? '<span class="badge badge-deny">LOCKED</span>' : '<span class="badge badge-ok">OPEN</span>'}</td>
                    <td style="white-space:normal;">${escapeHtml(ev.detail)}</td>
                </tr>
            `).join('');

            dom.recoveryWorkbenchBody.innerHTML = `
                <div class="studio-card">
                    <h4>FIX ORDER STATE &amp; LOCKOUT (${escapeHtml(scen.scenario_name)}) <span class="prov-pill prov-simulated">SIMULATED</span></h4>
                    <div style="margin-bottom:6px;">
                        Lockout: <span class="badge ${scen.lockout_active ? 'badge-deny' : 'badge-ok'}">${scen.lockout_active ? 'LOCKOUT_ACTIVE' : 'CLEAR'}</span>
                        Can Submit New: <span class="badge ${scen.can_submit_new_order ? 'badge-ok' : 'badge-deny'}">${scen.can_submit_new_order}</span>
                        Journal: <span class="badge badge-nominal">${escapeHtml(scen.journal_format)}</span>
                    </div>
                    <table class="data-table">
                        <thead><tr><th>CLIENT REF</th><th>SYM</th><th>QTY</th><th>FIX STATE</th><th>VERIFIED FILL</th><th>UNCONFIRMED</th><th>CONFIRMED</th></tr></thead>
                        <tbody>${orderRows}</tbody>
                    </table>
                    <h4 style="margin-top:8px;">DURABLE JOURNAL HEAD (SHA-256)</h4>
                    <div class="kv-val" style="color:var(--accent-cyan); font-size:9.5px;">${escapeHtml(scen.journal_chain_head)}</div>
                </div>
                <div class="studio-card">
                    <h4>RECONCILIATION EVENT TIMELINE</h4>
                    <table class="data-table">
                        <thead><tr><th>STEP</th><th>EVENT</th><th>FIX STATE</th><th>GATE</th><th>DETAIL</th></tr></thead>
                        <tbody>${timelineRows}</tbody>
                    </table>
                </div>
            `;
        }
    }

    function updateBullishnessBadge() {
        if (!window.bullishnessSelector) return;
        const cfg = window.bullishnessSelector.getVisualConfig();
        if (dom.bullishnessModeBadge) {
            dom.bullishnessModeBadge.className = `badge ${cfg.badgeClass}`;
            dom.bullishnessModeBadge.textContent = cfg.badgeText;
        }
        if (dom.bullishnessModeSelect) {
            dom.bullishnessModeSelect.value = cfg.mode;
        }
    }

    function renderTradingDesks(desks) {
        if (!dom.deskMatrixBody || !desks) return;
        dom.deskMatrixBody.innerHTML = desks.map(rawDesk => {
            const d = window.bullishnessSelector ? window.bullishnessSelector.transformDeskForDisplay(rawDesk) : rawDesk;
            const readinessBadge = d.execution_readiness === 'EXECUTION_READY' ? 'badge-ok' : (d.execution_readiness === 'SIMULATED_ONLY' ? 'badge-advisory' : 'badge-stress');
            const riskBadge = d.risk_level === 0 ? 'badge-ok' : (d.risk_level === 1 ? 'badge-advisory' : 'badge-stress');
            const buyPct = ((d.displayBuyPressure !== undefined ? d.displayBuyPressure : d.buy_pressure) * 100).toFixed(1);
            const intensityPct = ((d.displayIntensity !== undefined ? d.displayIntensity : d.decision_intensity) * 100).toFixed(1);
            const customStyle = d.deskGlowStyle || '';
            const intentStr = d.order_intent ? `<br><span style="font-size:7.5px; color:var(--text-muted);">${escapeHtml(d.order_intent)}</span>` : '';
            const depthStr = d.liquidity_depth_m ? `$${d.liquidity_depth_m.toFixed(1)}M` : `${d.active_orders} orders`;

            return `
                <tr style="${customStyle}">
                    <td class="sym-col">${escapeHtml(d.desk_id)}${intentStr}</td>
                    <td class="class-col">${escapeHtml(d.asset_class)}</td>
                    <td style="color:var(--accent-green); font-weight:700;">${buyPct}%</td>
                    <td style="color:var(--accent-crimson);">${(d.sell_pressure * 100).toFixed(1)}%</td>
                    <td style="font-weight:700;">${intensityPct}%</td>
                    <td>${depthStr}</td>
                    <td><span class="badge ${riskBadge}">LEVEL ${d.risk_level}</span></td>
                    <td><span class="badge ${readinessBadge}">${escapeHtml(d.execution_readiness)}</span></td>
                    <td><span class="prov-pill prov-${state.wsConnected ? 'measured' : 'simulated'}">${state.wsConnected ? 'MEASURED' : 'SIMULATED'}</span></td>
                </tr>
            `;
        }).join('');
    }

    function renderHeader() {
        if (state.runtimeMode === 'NOMINAL_EXECUTION') {
            dom.runtimeModeBadge.className = 'badge badge-nominal';
            dom.runtimeModeBadge.textContent = 'NOMINAL_EXECUTION';
            dom.failClosedBadge.className = 'badge badge-ok';
            dom.failClosedBadge.textContent = 'FAIL_CLOSED_READY';
            dom.metaGovBadge.className = 'badge badge-ok';
            dom.metaGovBadge.textContent = 'RESEARCH_READY';
        } else if (state.runtimeMode === 'STRESS_OVERRIDE') {
            dom.runtimeModeBadge.className = 'badge badge-warn';
            dom.runtimeModeBadge.textContent = 'STRESS_OVERRIDE';
            dom.failClosedBadge.className = 'badge badge-warn';
            dom.failClosedBadge.textContent = 'EXPOSURE_FROZEN';
            dom.metaGovBadge.className = 'badge badge-warn';
            dom.metaGovBadge.textContent = 'RESIDUAL_ELEVATED';
        } else if (state.runtimeMode === 'META_LOCKED') {
            dom.runtimeModeBadge.className = 'badge badge-stress';
            dom.runtimeModeBadge.textContent = 'META_LOCKED';
            dom.failClosedBadge.className = 'badge badge-stress';
            dom.failClosedBadge.textContent = 'FAIL_CLOSED_ACTIVE';
            dom.metaGovBadge.className = 'badge badge-stress';
            dom.metaGovBadge.textContent = 'META_LOCK_ENGAGED';
        }

        dom.headerLatencyVal.textContent = `${state.p50LatencyNs.toFixed(1)} ns / ${state.p99LatencyNs.toFixed(0)} ns`;
        dom.headerThroughputVal.textContent = `${state.throughputOpsSec.toLocaleString()} ops/s`;
        dom.headerAllocVal.textContent = `${state.allocationScale.toFixed(3)}x`;

        setProvPill(dom.headerLatencyProv, state.telemetryProvenance.pipeline_latency_ns);
        setProvPill(dom.headerThroughputProv, state.telemetryProvenance.pipeline_latency_ns);
        setProvPill(dom.headerAllocProv, state.telemetryProvenance.allocation_scale);
        setProvPill(dom.headerBrokerProv, state.telemetryProvenance.live_broker_execution);
        setProvPill(dom.assetMatrixProv, state.telemetryProvenance.market_prices);
        setProvPill(dom.visProvBadge, state.telemetryProvenance.pipeline_latency_ns);
        setProvPill(dom.deskMatrixProv, state.wsConnected ? 'MEASURED' : 'SIMULATED');
    }

    function renderAssetMatrix() {
        if (!dom.assetMatrixBody) return;

        const filtered = state.assets.filter(a => {
            if (state.activeAssetClassFilter !== 'ALL' && a.class !== state.activeAssetClassFilter) return false;
            if (state.activeLiquidityTierFilter !== 'ALL' && a.tier !== state.activeLiquidityTierFilter) return false;
            if (state.activeVolatilityBandFilter !== 'ALL') {
                if (state.activeVolatilityBandFilter === 'LOW' && a.vol >= 15) return false;
                if (state.activeVolatilityBandFilter === 'MEDIUM' && (a.vol < 15 || a.vol > 40)) return false;
                if (state.activeVolatilityBandFilter === 'HIGH' && a.vol <= 40) return false;
            }
            if (state.activeGovernanceFlagFilter !== 'ALL' && a.trigger !== state.activeGovernanceFlagFilter) return false;
            if (state.searchTerm) {
                const term = state.searchTerm.toLowerCase();
                if (!a.symbol.toLowerCase().includes(term) && !a.class.toLowerCase().includes(term)) return false;
            }
            return true;
        });

        dom.assetMatrixBody.innerHTML = filtered.map(rawAsset => {
            const a = window.bullishnessSelector ? window.bullishnessSelector.transformAssetForDisplay(rawAsset) : rawAsset;
            let triggerBadge = 'badge-nominal';
            if (a.trigger === 'ADVISORY') triggerBadge = 'badge-advisory';
            if (a.trigger === 'STRESS') triggerBadge = 'badge-stress';
            const rowClass = a.rowClass || '';
            const volVal = a.displayVol !== undefined ? a.displayVol : a.vol;
            const depthVal = a.displayDepth !== undefined ? a.displayDepth : a.depth;
            const prov = a.provenance || state.telemetryProvenance.market_prices || 'SIMULATED';

            return `
                <tr class="${rowClass}">
                    <td class="sym-col">${escapeHtml(a.symbol)}</td>
                    <td class="class-col">${escapeHtml(a.class)}</td>
                    <td>$${a.price.toFixed(a.price < 10 ? 4 : 2)}</td>
                    <td>${volVal.toFixed(1)}%</td>
                    <td>$${depthVal.toFixed(1)}M</td>
                    <td><span class="badge badge-ok" style="font-size:8px;">${escapeHtml(a.trust)}</span></td>
                    <td>${a.residual.toFixed(3)}</td>
                    <td><span class="badge ${triggerBadge}">${escapeHtml(a.trigger)}</span></td>
                    <td><span class="prov-pill prov-${escapeHtml(prov.toLowerCase())}">${escapeHtml(prov)}</span></td>
                    <td>
                        <button class="btn btn-xs btn-primary tune-btn" data-sym="${escapeHtml(a.symbol)}">TUNE (${a.scale.toFixed(2)}x)</button>
                    </td>
                </tr>
            `;
        }).join('');

        document.querySelectorAll('.tune-btn').forEach(btn => {
            btn.addEventListener('click', (e) => {
                const sym = e.target.getAttribute('data-sym');
                const asset = state.assets.find(x => x.symbol === sym);
                if (asset) {
                    asset.scale = asset.scale === 1.0 ? 0.5 : (asset.scale === 0.5 ? 0.0 : 1.0);
                    logTrace(`Tuned scale factor for asset ${sym} to ${asset.scale.toFixed(2)}x`, 'warn');
                    renderAssetMatrix();
                }
            });
        });
    }

    function renderLayerStack() {
        if (!dom.layerStackGrid) return;
        const cfg = window.bullishnessSelector ? window.bullishnessSelector.getVisualConfig() : { mode: 'STANDARD', upwardMomentumLayers: [] };

        dom.layerStackGrid.innerHTML = state.layers.map(l => {
            let cardClass = 'layer-card active';
            let dotClass = 'layer-status-dot';
            let statusText = 'NOMINAL';

            if (state.runtimeMode === 'STRESS_OVERRIDE' && l.num >= 13) {
                cardClass = 'layer-card stress';
                dotClass = 'layer-status-dot warn';
                statusText = 'OVERRIDE';
            } else if (state.runtimeMode === 'META_LOCKED' && l.num >= 13) {
                cardClass = 'layer-card meta-locked';
                dotClass = 'layer-status-dot locked';
                statusText = 'META_LOCKED';
            }

            if (cfg.upwardMomentumLayers && cfg.upwardMomentumLayers.includes(l.num)) {
                if (cfg.mode === 'CONSERVATIVE') cardClass += ' upward-momentum-conservative';
                else if (cfg.mode === 'HYPER') cardClass += ' upward-momentum-hyper';
            }

            return `
                <div class="${cardClass}">
                    <div style="display:flex; justify-content:space-between; align-items:center;">
                        <span class="layer-num">L${l.num}</span>
                        <span class="${dotClass}"></span>
                    </div>
                    <div class="layer-name" title="${escapeHtml(l.name)}">${escapeHtml(l.name)}</div>
                    <div style="font-size:8px; color:var(--text-muted); font-family:var(--font-mono); display:flex; justify-content:space-between;">
                        <span>STATE:</span>
                        <strong style="color:var(--text-main);">${statusText}</strong>
                    </div>
                </div>
            `;
        }).join('');

        dom.layerActiveCount.textContent = '19 / 19 ACTIVE';
    }

    function renderSubsystemHealth() {
        if (state.faults.wnfsGap) {
            dom.wnfsHealthVal.textContent = 'DEGRADED (GAP DETECTED)';
            dom.wnfsHealthVal.className = 'card-value status-fault';
            dom.wnfsHealthSub.textContent = 'Sequence Gap Dropped Frame #0x04f2c1';
        } else {
            dom.wnfsHealthVal.textContent = '100.0% INTEGRITY';
            dom.wnfsHealthVal.className = 'card-value status-ok';
            dom.wnfsHealthSub.textContent = '0 Gap Drops • 0 Corrupt Frames';
        }

        if (state.runtimeMode === 'STRESS_OVERRIDE') {
            dom.stressStateVal.textContent = 'STRESS OVERRIDE ENGAGED';
            dom.stressStateVal.className = 'card-value status-warn';
            dom.stressStateSub.textContent = 'Crash Dampening: 0.10x Baseline Scale';
        } else if (state.runtimeMode === 'META_LOCKED') {
            dom.stressStateVal.textContent = 'CRISIS OVERRIDE ACTIVE';
            dom.stressStateVal.className = 'card-value status-fault';
            dom.stressStateSub.textContent = 'Exposure Freeze: 0.00x Hard Cap';
        } else {
            dom.stressStateVal.textContent = 'NOMINAL';
            dom.stressStateVal.className = 'card-value status-ok';
            dom.stressStateSub.textContent = 'Crash Dampening: 1.00x Baseline';
        }

        if (state.metaGovernanceLocked) {
            dom.metaLockVal.textContent = 'LOCKED (Residual Breached)';
            dom.metaLockVal.className = 'card-value status-fault';
            dom.metaLockSub.textContent = `Residual Sum: ${state.currentMetaResidual.toFixed(3)} > 0.050 Ceiling`;
        } else {
            dom.metaLockVal.textContent = `UNLOCKED (${state.currentMetaResidual.toFixed(3)} Sum)`;
            dom.metaLockVal.className = 'card-value status-ok';
            dom.metaLockSub.textContent = 'Threshold Ceiling: 0.050';
        }
    }

    function renderRuntimeCallPreview() {
        if (!dom.runtimeCallPreview) return;
        const inputObj = {
            seed: state.studio.seed,
            cycle_sequence_id: state.cycleSequenceId,
            layer_mask: state.activeLayerMask,
            telemetry_provenance: state.telemetryProvenance,
            wnfs_stream: {
                ticks_ingested: state.cycleSequenceId * 4,
                gap_detected: state.faults.wnfsGap
            },
            anomaly: {
                volatility_spike: state.faults.priceShockPct !== 0.0,
                liquidity_break: state.faults.liquidityDegraded
            },
            governance: {
                residual_sum: state.metaGovernanceLocked ? 0.142 : state.currentMetaResidual,
                stress_level: state.runtimeMode,
                allocation_scale: state.allocationScale
            }
        };
        dom.runtimeCallPreview.textContent = `// Deterministic Execution Step Preview\n` + JSON.stringify(inputObj, null, 2);
    }

    function renderTicker() {
        if (!dom.tickerTrack) return;
        const rng = studioEngine.createMulberry32((state.studio.seed + state.cycleSequenceId) >>> 0);
        const items = state.assets.map(a => {
            const chg = (rng.nextFloat() - 0.48) * 1.5;
            const chgClass = chg >= 0 ? 'chg' : 'chg down';
            const sign = chg >= 0 ? '+' : '';
            return `
                <div class="ticker-item">
                    <span class="sym">${escapeHtml(a.symbol)}</span>:
                    <span class="val">$${a.price.toFixed(a.price < 10 ? 4 : 2)}</span>
                    <span class="${chgClass}">(${sign}${chg.toFixed(2)}%)</span>
                </div>
            `;
        }).join('');
        dom.tickerTrack.innerHTML = items + items;
    }

    function downloadTextFile(filename, content, mimeType) {
        const blob = new Blob([content], { type: mimeType });
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = filename;
        document.body.appendChild(a);
        a.click();
        document.body.removeChild(a);
        URL.revokeObjectURL(url);
    }

    function setupEventListeners() {
        if (dom.bullishnessModeSelect) {
            dom.bullishnessModeSelect.addEventListener('change', (e) => {
                if (window.bullishnessSelector) {
                    window.bullishnessSelector.setMode(e.target.value);
                    logTrace(`Bullishness Analysis Lens switched to ${e.target.value}`, 'info');
                }
            });
        }

        if (window.bullishnessSelector) {
            window.bullishnessSelector.onModeChange(() => {
                updateBullishnessBadge();
                renderAssetMatrix();
                renderLayerStack();
                renderSubsystemHealth();
            });
        }

        // Studio Tab Switching
        dom.studioTabButtons.forEach(btn => {
            btn.addEventListener('click', () => {
                dom.studioTabButtons.forEach(b => b.classList.remove('active'));
                dom.studioTabContents.forEach(c => c.classList.remove('active'));
                btn.classList.add('active');
                const target = btn.getAttribute('data-studiotab');
                state.activeStudioTab = target;
                const el = document.getElementById(`studiotab-${target}`);
                if (el) el.classList.add('active');
            });
        });

        // Timeline Prev / Next
        if (dom.btnPrevDecision) {
            dom.btnPrevDecision.addEventListener('click', () => {
                const len = (state.studio.bundle && state.studio.bundle.primary_run.decisions.length) || 1;
                state.studio.selectedDecisionIdx = (state.studio.selectedDecisionIdx - 1 + len) % len;
                renderStudioAll();
            });
        }
        if (dom.btnNextDecision) {
            dom.btnNextDecision.addEventListener('click', () => {
                const len = (state.studio.bundle && state.studio.bundle.primary_run.decisions.length) || 1;
                state.studio.selectedDecisionIdx = (state.studio.selectedDecisionIdx + 1) % len;
                renderStudioAll();
            });
        }

        // Recovery Scenario Switching
        dom.recoveryScenarioBtns.forEach(btn => {
            btn.addEventListener('click', () => {
                dom.recoveryScenarioBtns.forEach(b => b.classList.remove('active'));
                btn.classList.add('active');
                state.studio.selectedRecoveryScenario = btn.getAttribute('data-scen');
                renderRecoveryWorkbench();
            });
        });

        // Seeded Replay & Compound-Failure Controls
        if (dom.btnReplayScenario) {
            dom.btnReplayScenario.addEventListener('click', replaySeededStudio);
        }
        [
            dom.studioPolicyASelect,
            dom.studioPolicyBSelect,
            dom.studioLiquidityRegimeSelect,
            dom.toggleStaleData,
            dom.toggleFeedDivergence,
            dom.toggleLiquidityDrop,
            dom.toggleDelayedAck,
            dom.toggleDuplicateEvents,
            dom.toggleSimulatedRestart,
            dom.toggleWnfsGap,
            dom.toggleCrisisOverride
        ].forEach(el => {
            if (el) el.addEventListener('change', replaySeededStudio);
        });

        // Export & Runtime JSON Import
        if (dom.btnExportBundleJson) {
            dom.btnExportBundleJson.addEventListener('click', () => {
                if (!state.studio.bundle) return;
                downloadTextFile(
                    `decision_assurance_bundle_seed_${state.studio.seed}.json`,
                    JSON.stringify(state.studio.bundle, null, 2),
                    'application/json'
                );
                logTrace('Exported canonical Decision Assurance JSON bundle', 'success');
            });
        }
        if (dom.btnExportReportMd) {
            dom.btnExportReportMd.addEventListener('click', () => {
                if (!state.studio.bundle) return;
                downloadTextFile(
                    `decision_assurance_report_seed_${state.studio.seed}.md`,
                    studioEngine.renderMarkdownReport(state.studio.bundle),
                    'text/markdown'
                );
                logTrace('Exported Markdown qualification report', 'success');
            });
        }
        if (dom.btnExportReportHtml) {
            dom.btnExportReportHtml.addEventListener('click', () => {
                if (!state.studio.bundle) return;
                downloadTextFile(
                    `decision_assurance_report_seed_${state.studio.seed}.html`,
                    studioEngine.renderHtmlReport(state.studio.bundle),
                    'text/html'
                );
                logTrace('Exported standalone HTML qualification report', 'success');
            });
        }
        if (dom.btnLoadRuntimeBundle && dom.runtimeBundleFileInput) {
            dom.btnLoadRuntimeBundle.addEventListener('click', () => dom.runtimeBundleFileInput.click());
            dom.runtimeBundleFileInput.addEventListener('change', (e) => {
                const file = e.target.files && e.target.files[0];
                if (!file) return;
                const reader = new FileReader();
                reader.onload = () => {
                    try {
                        const parsed = JSON.parse(String(reader.result));
                        if (!parsed || !parsed.primary_run || !parsed.policy_comparison) {
                            throw new Error('Invalid Decision Assurance bundle schema');
                        }
                        const firstProv = (parsed.primary_run.decisions && parsed.primary_run.decisions[0] && parsed.primary_run.decisions[0].telemetry_provenance) || {};
                        const bundleTag = firstProv.market_prices || 'SIMULATED';
                        syncUIFromBundle(parsed, `RUNTIME_FILE(${file.name})`, bundleTag);
                        logTrace(`Loaded runtime JSON bundle from ${file.name} [${bundleTag}]`, 'success');
                    } catch (err) {
                        logTrace(`Failed to load runtime JSON: ${err.message}`, 'error');
                    }
                };
                reader.readAsText(file);
            });
        }

        // Asset Filters
        dom.assetClassFilterGroup.addEventListener('click', (e) => {
            if (e.target.classList.contains('filter-btn')) {
                dom.assetClassFilterGroup.querySelectorAll('.filter-btn').forEach(b => b.classList.remove('active'));
                e.target.classList.add('active');
                state.activeAssetClassFilter = e.target.getAttribute('data-class');
                renderAssetMatrix();
            }
        });
        dom.assetSearchInput.addEventListener('input', (e) => { state.searchTerm = e.target.value; renderAssetMatrix(); });
        dom.liquidityTierFilter.addEventListener('change', (e) => { state.activeLiquidityTierFilter = e.target.value; renderAssetMatrix(); });
        dom.volatilityBandFilter.addEventListener('change', (e) => { state.activeVolatilityBandFilter = e.target.value; renderAssetMatrix(); });
        dom.governanceFlagFilter.addEventListener('change', (e) => { state.activeGovernanceFlagFilter = e.target.value; renderAssetMatrix(); });

        // Dev Lab Tabs
        dom.tabButtons.forEach(btn => {
            btn.addEventListener('click', () => {
                dom.tabButtons.forEach(b => b.classList.remove('active'));
                dom.tabContents.forEach(c => c.classList.remove('active'));
                btn.classList.add('active');
                const tabId = btn.getAttribute('data-tab');
                document.getElementById(`tab-${tabId}`).classList.add('active');
            });
        });

        if (dom.abiStructSelect && dom.abiStructDefinition) {
            dom.abiStructDefinition.textContent = state.abiStructs[dom.abiStructSelect.value];
            dom.abiStructSelect.addEventListener('change', (e) => {
                const selected = e.target.value;
                if (state.abiStructs[selected]) {
                    dom.abiStructDefinition.textContent = state.abiStructs[selected];
                }
            });
        }

        if (dom.btnClearTrace) {
            dom.btnClearTrace.addEventListener('click', () => {
                if (dom.deterministicTraceLog) dom.deterministicTraceLog.innerHTML = '';
            });
        }

        // Sandbox Fault Injection
        dom.btnInjectSequenceGap.addEventListener('click', () => {
            state.faults.wnfsGap = true;
            if (dom.toggleWnfsGap) dom.toggleWnfsGap.checked = true;
            logTrace('FAULT INJECTED: WNFS Stream Sequence Gap Detected (#0x04f2c1)', 'error');
            replaySeededStudio();
        });
        dom.btnInjectStressOverride.addEventListener('click', () => {
            state.faults.crisisOverride = true;
            if (dom.toggleCrisisOverride) dom.toggleCrisisOverride.checked = true;
            logTrace('FAULT INJECTED: Systemic Crisis Override & Meta-Governance Lock Activated', 'error');
            replaySeededStudio();
        });
        dom.btnInjectPriceShockUp.addEventListener('click', () => {
            state.faults.priceShockPct = 0.05;
            logTrace('PRICE SHOCK INJECTED: +5.0% Volatility Expansion Impulse', 'warn');
            stepExecutionCycle();
        });
        dom.btnInjectPriceShockDown.addEventListener('click', () => {
            state.faults.priceShockPct = -0.10;
            logTrace('PRICE SHOCK INJECTED: -10.0% Structural Liquidity Breakdown Shock', 'error');
            stepExecutionCycle();
        });
        dom.btnInjectLiquidityDrop.addEventListener('click', () => {
            state.faults.liquidityDegraded = true;
            if (dom.toggleLiquidityDrop) dom.toggleLiquidityDrop.checked = true;
            logTrace('LIQUIDITY INJECTED: 70% Order Book Liquidity Depth Deficit', 'warn');
            replaySeededStudio();
        });
        dom.btnResetNominal.addEventListener('click', () => {
            state.faults.wnfsGap = false;
            state.faults.crisisOverride = false;
            state.faults.priceShockPct = 0.0;
            state.faults.liquidityDegraded = false;
            [
                dom.toggleStaleData, dom.toggleFeedDivergence, dom.toggleLiquidityDrop,
                dom.toggleDelayedAck, dom.toggleDuplicateEvents, dom.toggleSimulatedRestart,
                dom.toggleWnfsGap, dom.toggleCrisisOverride
            ].forEach(el => { if (el) el.checked = false; });
            if (dom.studioLiquidityRegimeSelect) dom.studioLiquidityRegimeSelect.value = 'NORMAL';
            logTrace('SYSTEM RESET: Restored AILEE Unified Runtime to NOMINAL_EXECUTION State', 'success');
            replaySeededStudio();
        });

        dom.btnRunSingleCycle.addEventListener('click', () => {
            logTrace('Single Master Execution Cycle Triggered (Layers 1..19 Evaluated)', 'info');
            stepExecutionCycle(1);
        });
        dom.btnRunBatchCycles.addEventListener('click', () => {
            logTrace('Batch Execution Triggered: 100 Deterministic Cycles Evaluated', 'info');
            stepExecutionCycle(100);
        });
        dom.btnToggleLoop.addEventListener('click', () => {
            state.autoRunLoop = !state.autoRunLoop;
            if (state.autoRunLoop) {
                dom.btnToggleLoop.textContent = 'AUTORUN (ACTIVE)';
                dom.btnToggleLoop.className = 'btn btn-danger btn-sm';
                logTrace('AUTORUN LOOP ENGAGED (60 FPS Deterministic Cycle)', 'warn');
                state.autoRunInterval = setInterval(() => stepExecutionCycle(1), 16);
            } else {
                dom.btnToggleLoop.textContent = 'AUTORUN (60 FPS)';
                dom.btnToggleLoop.className = 'btn btn-secondary btn-sm';
                logTrace('AUTORUN LOOP DISENGAGED', 'info');
                clearInterval(state.autoRunInterval);
            }
        });

        // Visual Tabs
        dom.visTabButtons.forEach(btn => {
            btn.addEventListener('click', () => {
                dom.visTabButtons.forEach(b => b.classList.remove('active'));
                dom.visCanvases.forEach(c => c.classList.remove('active'));
                btn.classList.add('active');
                const visTab = btn.getAttribute('data-vistab');
                state.activeVisTab = visTab;
                const canvasMap = {
                    latency: 'visCanvasLatency',
                    throughput: 'visCanvasThroughput',
                    anomaly: 'visCanvasAnomaly',
                    recon: 'visCanvasRecon',
                    membrane: 'visCanvasMembrane'
                };
                const targetCanvas = document.getElementById(canvasMap[visTab]);
                if (targetCanvas) targetCanvas.classList.add('active');
            });
        });
    }

    function hydrateInitialBundle() {
        const params = new URLSearchParams(window.location.search);
        const bundleUrl = params.get('bundle');
        const fallbackBundle = window.AILEE_STUDIO_FIXTURES || studioEngine.buildStudioBundle(42, {}, 'baseline_v1', 'strict_v2');

        syncUIFromBundle(fallbackBundle, 'PREBUNDLED_DETERMINISTIC_FIXTURE', 'SIMULATED');

        if (bundleUrl && typeof fetch === 'function') {
            fetch(bundleUrl)
                .then(res => {
                    if (!res.ok) throw new Error(`HTTP ${res.status}`);
                    return res.json();
                })
                .then(loaded => {
                    if (loaded && loaded.primary_run && loaded.policy_comparison) {
                        const firstProv = (loaded.primary_run.decisions && loaded.primary_run.decisions[0] && loaded.primary_run.decisions[0].telemetry_provenance) || {};
                        const bundleTag = firstProv.market_prices || 'SIMULATED';
                        syncUIFromBundle(loaded, `RUNTIME_BUNDLE(${bundleUrl})`, bundleTag);
                        logTrace(`Hydrated Studio from runtime JSON bundle: ${bundleUrl} [${bundleTag}]`, 'success');
                    }
                })
                .catch(() => {
                    logTrace(`Runtime bundle fetch unavailable (${bundleUrl}); active SIMULATED pre-bundled fixture`, 'warn');
                });
        }
    }

    function init() {
        setInterval(updateClock, 200);
        setupEventListeners();
        updateBullishnessBadge();
        renderTradingDesks(state.desks);
        hydrateInitialBundle();
        logTrace('AILEE Finance Decision Assurance Studio v26.1.0 Initialized (Offline Zero-Brokerage)', 'success');
        stepExecutionCycle(1);

        if (window.AFWSXClient) {
            const client = new window.AFWSXClient({ port: 9002, path: '/ailee/finance/runtime' });

            client.onStatusChange((isConnected, url) => {
                state.wsConnected = isConnected;
                if (dom.wsServerStatus) {
                    dom.wsServerStatus.textContent = isConnected ? `CONNECTED (${url})` : 'DISCONNECTED (OFFLINE)';
                    dom.wsServerStatus.style.color = isConnected ? 'var(--accent-green)' : 'var(--accent-gold)';
                }
                if (dom.streamToggleBtn) {
                    dom.streamToggleBtn.textContent = isConnected ? 'STREAM: AF-WSX LIVE' : 'STREAM: OFFLINE';
                    dom.streamToggleBtn.className = isConnected ? 'btn btn-success btn-sm' : 'btn btn-secondary btn-sm';
                }
                state.telemetryProvenance.pipeline_latency_ns = isConnected ? 'MEASURED' : 'SIMULATED';
                state.telemetryProvenance.market_prices = isConnected ? 'MEASURED' : 'SIMULATED';
                renderHeader();
                logTrace(isConnected ? `AF-WSX Live Stream Connected to ${url}` : `AF-WSX Offline (using seeded SIMULATED telemetry)`, isConnected ? 'success' : 'info');
            });

            client.onMessage((msg) => {
                if (!msg || !msg.module) return;
                if (msg.flags) {
                    if (msg.flags.meta_locked) {
                        state.runtimeMode = 'META_LOCKED';
                        state.metaGovernanceLocked = 1;
                        state.allocationScale = 0.00;
                    } else if (msg.flags.stress_override) {
                        state.runtimeMode = 'STRESS_OVERRIDE';
                        state.allocationScale = 0.10;
                    } else {
                        state.runtimeMode = 'NOMINAL_EXECUTION';
                        state.metaGovernanceLocked = 0;
                        state.allocationScale = 1.00;
                    }
                }
                if (msg.module === 'runtime' && msg.state && msg.state.cycle_sequence_id) {
                    state.cycleSequenceId = msg.state.cycle_sequence_id;
                } else if (msg.module === 'pipeline' && msg.metrics) {
                    if (msg.metrics.p50_latency_ns) state.p50LatencyNs = msg.metrics.p50_latency_ns;
                    if (msg.metrics.p99_latency_ns) state.p99LatencyNs = msg.metrics.p99_latency_ns;
                    if (msg.metrics.p99_9_latency_ns) state.p999LatencyNs = msg.metrics.p99_9_latency_ns;
                    if (msg.metrics.throughput_ops_sec) state.throughputOpsSec = msg.metrics.throughput_ops_sec;
                    state.telemetryProvenance.pipeline_latency_ns = 'MEASURED';
                } else if (msg.module === 'asset' && msg.state && msg.state.evaluations) {
                    msg.state.evaluations.forEach(ev => {
                        const existing = state.assets.find(a => a.symbol === ev.symbol);
                        if (existing) {
                            existing.price = ev.price;
                            existing.vol = ev.volatility;
                            existing.depth = ev.liquidity_depth_m;
                            existing.trust = ev.trust_gating;
                            existing.residual = ev.recon_residual;
                            existing.trigger = ev.trigger;
                            existing.provenance = 'MEASURED';
                        }
                    });
                    state.telemetryProvenance.market_prices = 'MEASURED';
                } else if (msg.module === 'wnfs' && msg.state) {
                    state.faults.wnfsGap = msg.state.sequence_gaps > 0;
                } else if (msg.module === 'desk' && msg.state && msg.state.desks) {
                    renderTradingDesks(msg.state.desks);
                }

                renderHeader();
                renderAssetMatrix();
                renderLayerStack();
                renderSubsystemHealth();
                renderRuntimeCallPreview();
                renderTicker();
                if (window.AILEEV17_WebGL && window.AILEEV17_WebGL.updateData) {
                    window.AILEEV17_WebGL.updateData(state);
                }
            });
        }
    }

    window.addEventListener('DOMContentLoaded', init);

})();
