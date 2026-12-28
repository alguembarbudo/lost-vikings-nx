#!/usr/bin/env python3
"""Structural regression checks for native UI mode transitions.

These checks guard transition/reset semantics in v2_ui.cpp without SDL,
proprietary game data, devkitPro, or a running game. They are not runtime proof.
"""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
UI_CPP = (ROOT / "src/sdl/v2_ui.cpp").read_text(encoding="utf-8")


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    if start < 0:
        raise AssertionError(f"function signature not found: {signature}")
    opening = source.find("{", start)
    if opening < 0:
        raise AssertionError(f"function body not found: {signature}")
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError(f"unbalanced braces: {signature}")


class UiStateTransitionTests(unittest.TestCase):
    def test_title_transition_resets_password_and_inventory_only_on_change(self):
        body = function_body(UI_CPP, "void v2_ui_set_native_title_active(")
        self.assertIn("v2_ui_title_screen_active.exchange(active", body)
        self.assertIn("if (was_active != active)", body)
        for state in (
            "v2_ui_password_screen_active.store(false",
            "v2_ui_password_error.store(false",
            "v2_ui_inventory_open.store(false",
            "v2_ui_inventory_nav_edges.store(0",
        ):
            with self.subTest(state=state):
                self.assertIn(state, body)

    def test_entering_gameplay_clears_title_and_transient_ui(self):
        body = function_body(UI_CPP, "void v2_ui_set_gameplay_active(")
        enter = body.split("if (active)", 1)[1].split("} else {", 1)[0]
        self.assertIn("v2_ui_title_screen_active.store(false", enter)
        self.assertIn("v2_ui_password_screen_active.store(false", enter)
        self.assertIn("v2_ui_password_error.store(false", enter)
        self.assertIn("v2_ui_inventory_open.store(false", enter)
        self.assertIn("v2_ui_inventory_nav_edges.store(0", enter)

    def test_leaving_gameplay_closes_menu_pause_and_inventory(self):
        body = function_body(UI_CPP, "void v2_ui_set_gameplay_active(")
        leave = body.split("} else {", 1)[1]
        self.assertIn("v2_ui_menu_open.store(false", leave)
        self.assertIn("v2_ui_game_paused.store(false", leave)
        self.assertIn("v2_ui_inventory_open.store(false", leave)
        self.assertIn("v2_ui_inventory_nav_edges.store(0", leave)

    def test_gameplay_transition_is_edge_triggered_not_per_frame_reset(self):
        body = function_body(UI_CPP, "void v2_ui_set_gameplay_active(")
        self.assertIn("v2_ui_gameplay_active.exchange(active", body)
        self.assertIn("if (was_active != active)", body)
        # Menu and inventory must survive repeated active=true calls while gameplay ticks.
        self.assertEqual(body.count("v2_ui_inventory_open.store(false"), 2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
