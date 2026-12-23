/**
 * AILEE FINANCE — DETERMINISTIC CANVAS VISUALIZATION ENGINE
 * 60 FPS HTML5 Canvas Renderers for Latency, Throughput, Anomaly Radar, Recon & Membrane
 * Seeded/deterministic: all telemetry and radar vectors derive from runtime state.
 */

(function () {
    'use strict';

    const canvases = {
        latency: document.getElementById('visCanvasLatency'),
        throughput: document.getElementById('visCanvasThroughput'),
        anomaly: document.getElementById('visCanvasAnomaly'),
        recon: document.getElementById('visCanvasRecon'),
        membrane: document.getElementById('visCanvasMembrane')
    };

    const contexts = {};
    Object.keys(canvases).forEach(key => {
        if (canvases[key]) {
            contexts[key] = canvases[key].getContext('2d');
        }
    });

    // Circular History Buffers
    const history = {
        latencyP50: new Array(100).fill(84.7),
        latencyP99: new Array(100).fill(890.0),
        latencyP999: new Array(100).fill(1420.0),
        throughput: new Array(100).fill(1590000),
        reconBreaches: new Array(100).fill(0.012),
        anomalySignals: new Array(8).fill(0.15),
        provenanceLatency: 'SIMULATED',
        provenanceThroughput: 'SIMULATED',
        provenanceAnomaly: 'SIMULATED'
    };

    let animationFrameId = null;

    function resizeCanvas(canvas) {
        if (!canvas || !canvas.parentElement) return;
        const rect = canvas.parentElement.getBoundingClientRect();
        if (rect.width > 0 && rect.height > 0 && (canvas.width !== rect.width || canvas.height !== rect.height)) {
            canvas.width = rect.width;
            canvas.height = rect.height;
        }
    }

    // 1. LATENCY DISTRIBUTION RENDERER (p50, p99, p99.9)
    function renderLatency(ctx, canvas) {
        if (!ctx || !canvas) return;
        resizeCanvas(canvas);
        const w = canvas.width;
        const h = canvas.height;

        ctx.clearRect(0, 0, w, h);
        ctx.fillStyle = '#020610';
        ctx.fillRect(0, 0, w, h);

        ctx.strokeStyle = '#101c2e';
        ctx.lineWidth = 1;
        for (let y = 0; y < h; y += 30) {
            ctx.beginPath();
            ctx.moveTo(0, y);
            ctx.lineTo(w, y);
            ctx.stroke();
        }

        const cfg = window.bullishnessSelector ? window.bullishnessSelector.getVisualConfig() : { mode: 'STANDARD', fastPathWindowColor: 'rgba(0, 229, 255, 0.15)', accentColor: '#00e5ff' };
        const maxLatency = 2000.0; // ns

        for (let i = 0; i < history.latencyP50.length; i++) {
            if (history.latencyP50[i] < 100.0) {
                const x = (i / (history.latencyP50.length - 1)) * w;
                ctx.fillStyle = cfg.fastPathWindowColor;
                ctx.fillRect(x - 2, 0, 4, h);
            }
        }

        const drawLine = (data, color, lineWidth = 2) => {
            ctx.strokeStyle = color;
            ctx.lineWidth = lineWidth;
            ctx.beginPath();
            for (let i = 0; i < data.length; i++) {
                const x = (i / (data.length - 1)) * w;
                const norm = Math.min(1.0, data[i] / maxLatency);
                const y = h - (norm * (h - 20)) - 10;
                if (i === 0) ctx.moveTo(x, y);
                else ctx.lineTo(x, y);
            }
            ctx.stroke();
        };

        drawLine(history.latencyP999, '#ef4444');
        drawLine(history.latencyP99, '#f59e0b');
        const p50Color = cfg.accentColor || '#00e5ff';
        const p50Width = cfg.mode === 'HYPER' ? 3 : 2;
        drawLine(history.latencyP50, p50Color, p50Width);

        ctx.font = '10px "SF Mono", monospace';
        ctx.fillStyle = p50Color;
        ctx.fillText(`p50: ${history.latencyP50[history.latencyP50.length - 1].toFixed(1)} ns`, 10, 16);
        ctx.fillStyle = '#f59e0b';
        ctx.fillText(`p99: ${history.latencyP99[history.latencyP99.length - 1].toFixed(0)} ns`, 110, 16);
        ctx.fillStyle = '#ef4444';
        ctx.fillText(`p99.9: ${history.latencyP999[history.latencyP999.length - 1].toFixed(0)} ns`, 210, 16);
        ctx.fillStyle = '#94a3b8';
        ctx.fillText(`[${history.provenanceLatency}]`, Math.max(320, w - 95), 16);
    }

    // 2. THROUGHPUT OVER TIME RENDERER
    function renderThroughput(ctx, canvas) {
        if (!ctx || !canvas) return;
        resizeCanvas(canvas);
        const w = canvas.width;
        const h = canvas.height;

        ctx.clearRect(0, 0, w, h);
        ctx.fillStyle = '#020610';
        ctx.fillRect(0, 0, w, h);

        const cfg = window.bullishnessSelector ? window.bullishnessSelector.getVisualConfig() : { mode: 'STANDARD', accentColor: '#10b981' };
        const data = history.throughput;
        const minVal = 800000;
        const maxVal = 2000000;

        const strokeColor = cfg.mode === 'HYPER' ? '#00ff88' : '#10b981';
        const fillColor = cfg.mode === 'HYPER' ? 'rgba(0, 255, 136, 0.25)' : 'rgba(16, 185, 129, 0.15)';

        ctx.fillStyle = fillColor;
        ctx.strokeStyle = strokeColor;
        ctx.lineWidth = cfg.mode === 'HYPER' ? 3 : 2;

        ctx.beginPath();
        ctx.moveTo(0, h);
        for (let i = 0; i < data.length; i++) {
            const x = (i / (data.length - 1)) * w;
            const norm = (data[i] - minVal) / (maxVal - minVal);
            const y = h - (norm * (h - 20)) - 10;
            ctx.lineTo(x, y);
        }
        ctx.lineTo(w, h);
        ctx.closePath();
        ctx.fill();

        ctx.beginPath();
        for (let i = 0; i < data.length; i++) {
            const x = (i / (data.length - 1)) * w;
            const norm = (data[i] - minVal) / (maxVal - minVal);
            const y = h - (norm * (h - 20)) - 10;
            if (i === 0) ctx.moveTo(x, y);
            else ctx.lineTo(x, y);
        }
        ctx.stroke();

        ctx.font = '10px "SF Mono", monospace';
        ctx.fillStyle = '#10b981';
        ctx.fillText(`THROUGHPUT: ${data[data.length - 1].toLocaleString()} ops/sec [${history.provenanceThroughput}]`, 10, 16);
    }

    // 3. ANOMALY & RADAR DETECTOR RENDERER
    function renderAnomalyRadar(ctx, canvas, titleText) {
        if (!ctx || !canvas) return;
        resizeCanvas(canvas);
        const w = canvas.width;
        const h = canvas.height;
        const cx = w / 2;
        const cy = h / 2;
        const r = Math.min(w, h) * 0.38;

        ctx.clearRect(0, 0, w, h);
        ctx.fillStyle = '#020610';
        ctx.fillRect(0, 0, w, h);

        ctx.strokeStyle = '#182438';
        ctx.lineWidth = 1;
        for (let i = 1; i <= 3; i++) {
            ctx.beginPath();
            ctx.arc(cx, cy, (r / 3) * i, 0, Math.PI * 2);
            ctx.stroke();
        }

        const axes = 8;
        for (let i = 0; i < axes; i++) {
            const angle = (i / axes) * Math.PI * 2;
            ctx.beginPath();
            ctx.moveTo(cx, cy);
            ctx.lineTo(cx + Math.cos(angle) * r, cy + Math.sin(angle) * r);
            ctx.stroke();
        }

        ctx.fillStyle = 'rgba(245, 158, 11, 0.25)';
        ctx.strokeStyle = '#f59e0b';
        ctx.lineWidth = 2;
        ctx.beginPath();
        for (let i = 0; i < axes; i++) {
            const angle = (i / axes) * Math.PI * 2;
            const val = history.anomalySignals[i] || 0.2;
            const dist = r * val;
            const x = cx + Math.cos(angle) * dist;
            const y = cy + Math.sin(angle) * dist;
            if (i === 0) ctx.moveTo(x, y);
            else ctx.lineTo(x, y);
        }
        ctx.closePath();
        ctx.fill();
        ctx.stroke();

        ctx.font = '10px "SF Mono", monospace';
        ctx.fillStyle = '#f59e0b';
        ctx.fillText(`${titleText} [${history.provenanceAnomaly}]`, 10, 16);
    }

    // 4. RECON RESIDUALS RENDERER (vs 0.050 Ceiling)
    function renderReconResiduals(ctx, canvas) {
        if (!ctx || !canvas) return;
        resizeCanvas(canvas);
        const w = canvas.width;
        const h = canvas.height;
        ctx.clearRect(0, 0, w, h);
        ctx.fillStyle = '#020610';
        ctx.fillRect(0, 0, w, h);

        const maxVal = 0.20;
        const ceilY = h - (Math.min(1.0, 0.05 / maxVal) * (h - 24)) - 12;
        ctx.strokeStyle = '#ef4444';
        ctx.setLineDash([4, 4]);
        ctx.beginPath();
        ctx.moveTo(0, ceilY);
        ctx.lineTo(w, ceilY);
        ctx.stroke();
        ctx.setLineDash([]);

        ctx.strokeStyle = '#00e5ff';
        ctx.lineWidth = 2;
        ctx.beginPath();
        history.reconBreaches.forEach((val, i) => {
            const x = (i / (history.reconBreaches.length - 1)) * w;
            const y = h - (Math.min(1.0, val / maxVal) * (h - 24)) - 12;
            if (i === 0) ctx.moveTo(x, y);
            else ctx.lineTo(x, y);
        });
        ctx.stroke();

        const latest = history.reconBreaches[history.reconBreaches.length - 1];
        ctx.font = '10px "SF Mono", monospace';
        ctx.fillStyle = latest > 0.05 ? '#ef4444' : '#00e5ff';
        ctx.fillText(`RECON RESIDUAL SUM: ${latest.toFixed(4)} (CEILING 0.050) [${history.provenanceAnomaly}]`, 10, 16);
    }

    // MAIN RENDER LOOP
    function renderLoop() {
        if (canvases.latency && canvases.latency.classList.contains('active')) {
            renderLatency(contexts.latency, canvases.latency);
        }
        if (canvases.throughput && canvases.throughput.classList.contains('active')) {
            renderThroughput(contexts.throughput, canvases.throughput);
        }
        if (canvases.anomaly && canvases.anomaly.classList.contains('active')) {
            renderAnomalyRadar(contexts.anomaly, canvases.anomaly, 'ANOMALY RADAR: DETERMINISTIC STRESS & COMMON-MODE VECTOR');
        }
        if (canvases.recon && canvases.recon.classList.contains('active')) {
            renderReconResiduals(contexts.recon, canvases.recon);
        }
        if (canvases.membrane && canvases.membrane.classList.contains('active')) {
            renderAnomalyRadar(contexts.membrane, canvases.membrane, 'MEMBRANE ACTIVATION TOPOLOGY');
        }

        animationFrameId = requestAnimationFrame(renderLoop);
    }

    // DETERMINISTIC UPDATE DATA HOOK (STATE-DRIVEN)
    window.AILEEV17_WebGL = {
        updateData: function (state) {
            history.latencyP50.push(state.p50LatencyNs);
            history.latencyP50.shift();

            history.latencyP99.push(state.p99LatencyNs);
            history.latencyP99.shift();

            history.latencyP999.push(state.p999LatencyNs);
            history.latencyP999.shift();

            history.throughput.push(state.throughputOpsSec);
            history.throughput.shift();

            const residual = state.metaGovernanceLocked ? 0.142 : (state.currentMetaResidual !== undefined ? state.currentMetaResidual : 0.012);
            history.reconBreaches.push(residual);
            history.reconBreaches.shift();

            const prov = state.telemetryProvenance || {};
            history.provenanceLatency = prov.pipeline_latency_ns || 'SIMULATED';
            history.provenanceThroughput = prov.pipeline_latency_ns || 'SIMULATED';
            history.provenanceAnomaly = prov.market_prices || 'SIMULATED';

            const faults = state.faults || {};
            const studioFaults = (state.studio && state.studio.failureProfile) ? state.studio.failureProfile : {};
            const avgVol = (state.assets && state.assets.length)
                ? state.assets.reduce((acc, a) => acc + (a.vol || 0), 0) / (state.assets.length * 100.0)
                : 0.2;

            // Deterministic 8-axis stress vector derived from active system state
            history.anomalySignals[0] = Math.min(1.0, Math.max(0.12, avgVol));
            history.anomalySignals[1] = faults.wnfsGap || studioFaults.wnfs_gap ? 0.92 : 0.16;
            history.anomalySignals[2] = faults.crisisOverride || studioFaults.crisis_override ? 0.96 : 0.18;
            history.anomalySignals[3] = faults.liquidityDegraded || studioFaults.liquidity_drop ? 0.85 : 0.20;
            history.anomalySignals[4] = studioFaults.stale_data ? 0.88 : 0.15;
            history.anomalySignals[5] = studioFaults.feed_divergence ? 0.90 : 0.14;
            history.anomalySignals[6] = (studioFaults.delayed_ack || studioFaults.simulated_restart) ? 0.84 : 0.16;
            history.anomalySignals[7] = Math.min(1.0, Math.max(0.12, residual * 4.5));
        }
    };

    window.addEventListener('DOMContentLoaded', () => {
        renderLoop();
    });

})();
