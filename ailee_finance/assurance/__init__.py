"""AILEE Finance Decision Assurance Studio — offline deterministic engineering modules."""

from ailee_finance.assurance.consensus import (
    DependencyModelSignal,
    evaluate_dependency_consensus,
)
from ailee_finance.assurance.counterfactual import (
    FailureProfile,
    POLICY_PRESETS,
    PolicyConfig,
    compare_policies,
    generate_seeded_market_events,
    run_seeded_scenario,
)
from ailee_finance.assurance.determinism import (
    Mulberry32,
    PROVENANCE_MEASURED,
    PROVENANCE_SIMULATED,
    PROVENANCE_UNAVAILABLE,
    canonical_json,
    sha256_canonical,
)
from ailee_finance.assurance.flight_recorder import DecisionFlightRecorder
from ailee_finance.assurance.recovery_workbench import (
    FixOrderState,
    GovernedRecoveryWorkbench,
    RECOVERY_SCENARIOS,
    SimulatedIntentJournal,
    assert_recovery_invariants,
    run_all_recovery_scenarios,
    run_recovery_scenario,
)
from ailee_finance.assurance.reporting import (
    build_assurance_bundle,
    canonical_bundle_json,
    render_html_report,
    render_markdown_report,
)
from ailee_finance.assurance.risk_envelope import (
    STATUS_BOUNDED,
    STATUS_INSUFFICIENT_EVIDENCE,
    compute_risk_envelope,
)

__all__ = [
    "DecisionFlightRecorder",
    "DependencyModelSignal",
    "FailureProfile",
    "FixOrderState",
    "GovernedRecoveryWorkbench",
    "Mulberry32",
    "POLICY_PRESETS",
    "PROVENANCE_MEASURED",
    "PROVENANCE_SIMULATED",
    "PROVENANCE_UNAVAILABLE",
    "PolicyConfig",
    "RECOVERY_SCENARIOS",
    "STATUS_BOUNDED",
    "STATUS_INSUFFICIENT_EVIDENCE",
    "SimulatedIntentJournal",
    "assert_recovery_invariants",
    "build_assurance_bundle",
    "canonical_bundle_json",
    "canonical_json",
    "compare_policies",
    "compute_risk_envelope",
    "evaluate_dependency_consensus",
    "generate_seeded_market_events",
    "render_html_report",
    "render_markdown_report",
    "run_all_recovery_scenarios",
    "run_recovery_scenario",
    "run_seeded_scenario",
    "sha256_canonical",
]
