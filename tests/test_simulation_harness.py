from simulations.run_bitcoin_sync_simulation import run_bitcoin_sync_simulation


def test_synthetic_sync_simulation_continues_after_injected_gap(capsys):
    run_bitcoin_sync_simulation(num_ticks=50001)
    output = capsys.readouterr().out
    assert "Block Sequence Gaps Caught  : 1" in output
    assert "Gap Detection Accuracy Test : PASSED" in output
