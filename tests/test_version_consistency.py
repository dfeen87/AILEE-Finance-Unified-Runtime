"""Release metadata consistency checks for active distribution surfaces."""

import json
import re
from pathlib import Path

import ailee_finance


ROOT = Path(__file__).resolve().parents[1]
EXPECTED_VERSION = "26.0.0"


def test_active_release_metadata_is_consistent():
    assert ailee_finance.__version__ == EXPECTED_VERSION
    setup = (ROOT / "setup.py").read_text()
    assert f'version="{EXPECTED_VERSION}"' in setup
    assert (ROOT / "release" / "VERSION").read_text().strip() == EXPECTED_VERSION
    registry = json.loads((ROOT / "update_source.json").read_text())
    assert registry["version"] == EXPECTED_VERSION
    # Unreleased source metadata must not advertise a non-existent artifact.
    assert registry["update_channel"] == "unreleased"
    assert registry["fallback_payload_url"] is None

    cmake = (ROOT / "CMakeLists.txt").read_text()
    assert f"project(AILLE VERSION {EXPECTED_VERSION}" in cmake
    assert f"find_package(AILLE {EXPECTED_VERSION} CONFIG REQUIRED)" in (
        ROOT / "scripts" / "verify_cmake_consumer.sh"
    ).read_text()

    header = (ROOT / "aille.hpp").read_text()
    assert f'AILLE_VERSION = "{EXPECTED_VERSION}"' in header
    for name, value in zip(("MAJOR", "MINOR", "PATCH"), EXPECTED_VERSION.split(".")):
        assert re.search(rf"AILLE_VERSION_{name}\s*=\s*{value};", header)
    gateway = (ROOT / "ailee_runtime" / "fs_gateway" / "fs_gateway.hpp").read_text()
    assert f'FS_GATEWAY_VERSION = "{EXPECTED_VERSION}"' in gateway
    citation = (ROOT / "CITATION.cff").read_text()
    assert f"version: {EXPECTED_VERSION}" in citation

def test_release_build_and_documentation_version():
    makefile = (ROOT / "Makefile").read_text()
    assert f'echo "{EXPECTED_VERSION}" > release/VERSION' in makefile
    assert f'test_v{EXPECTED_VERSION.split(".")[0]}:' in makefile
    readme = (ROOT / "README.md").read_text()
    assert f'badge/version-{EXPECTED_VERSION}-' in readme
    assert f'ailee-finance-unified-runtime:{EXPECTED_VERSION}' in readme
    compose = (ROOT / "docker-compose.yml").read_text()
    assert f"image: ailee-finance-unified-runtime:{EXPECTED_VERSION}" in compose
    updater = (ROOT / "update.py").read_text()
    assert f'VERSION = "{EXPECTED_VERSION}"' in updater
    changelog = (ROOT / "CHANGELOG.md").read_text()
    assert f"## [{EXPECTED_VERSION}]" in changelog
    assert "## [25.0.2] - 2026-12-01" in changelog
    assert "## [25.0.0] - 2026-11-03" in changelog
    active_strings = {
        "ailee_runtime/fs_gateway/main.cpp": f"AILEE Finance Unified Runtime v{EXPECTED_VERSION}",
        "diagnostics.py": f"Runtime version identifier: {EXPECTED_VERSION}",
        "ailee_plugins/plugins/dashboard/index.html": f"V{EXPECTED_VERSION}",
        "ailee_hft_config.yaml": f'version: "{EXPECTED_VERSION}"',
        "simulations/run_bitcoin_sync_simulation.py": f"Runtime (v{EXPECTED_VERSION})",
        "docs/api/plugin_guide.md": f"find_package(AILLE {EXPECTED_VERSION} CONFIG REQUIRED)",
    }
    for path, expected in active_strings.items():
        assert expected in (ROOT / path).read_text(), path
