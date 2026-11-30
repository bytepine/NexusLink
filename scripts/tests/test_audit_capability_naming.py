# -*- coding: utf-8 -*-
# Copyright byteyang. All Rights Reserved.
"""audit_capability_naming.py — 动词规则 + 活树门禁。"""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from audit_capability_naming import (  # noqa: E402
    ALLOWED_FIRST_VERBS,
    _first_verb,
    _scan_capability_cpp_files,
    main,
)


def test_first_verb():
    assert _first_verb("GetAssetBlueprint") == "Get"
    assert _first_verb("SearchAsset") == "Search"
    assert _first_verb("ManageAssetLevel") == "Manage"
    assert _first_verb("HotReloadRuntimeLua") == "HotReload"


def test_allowed_verbs_cover_common_prefixes():
    for verb in ("Get", "Manage", "Create", "Search", "Spawn"):
        assert verb in ALLOWED_FIRST_VERBS


def test_scan_finds_runtime_and_editor_modules():
    files = _scan_capability_cpp_files()
    joined = "\n".join(p.as_posix() for p in files)
    assert "Source/NexusLink/" in joined
    assert "Source/NexusLinkEditor/" in joined
    assert any(p.name == "NexusGetAssetNiagaraSystemCapability.cpp" for p in files)


def test_live_tree_passes():
    assert main() == 0
