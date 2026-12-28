#!/usr/bin/env python3
"""Source-contract regression checks for Switch controller routing.

These checks guard the documented SDL-to-game input mapping without requiring
SDL, devkitPro, proprietary game data, or a running Switch/emulator. They are
structural checks, not runtime proof of controller behavior.
"""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
COOP_CPP = (ROOT / "src/sdl/v2_coop.cpp").read_text(encoding="utf-8")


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


class SwitchInputContractTests(unittest.TestCase):
    def test_action_buttons_keep_original_bit_assignments(self):
        body = function_body(COOP_CPP, "uint16_t button_bits(")
        expected = {
            "SDL_CONTROLLER_BUTTON_A": "0x4000",
            "SDL_CONTROLLER_BUTTON_B": "0x8000",
            "SDL_CONTROLLER_BUTTON_X": "0x40 | 0x80",
            "SDL_CONTROLLER_BUTTON_Y": "0x2000",
            "SDL_CONTROLLER_BUTTON_BACK": "0x1000",
        }
        for button, bits in expected.items():
            with self.subTest(button=button):
                self.assertRegex(
                    body,
                    rf"case {button}:\s*return {re.escape(bits)};",
                )

    def test_detached_joycon_sl_sr_are_side_specific(self):
        body = function_body(COOP_CPP, "uint16_t button_bits(")
        self.assertRegex(
            body,
            r"case SDL_CONTROLLER_BUTTON_PADDLE2: return \(left \|\| !separated\) \? 0x20 : 0;",
        )
        self.assertRegex(
            body,
            r"case SDL_CONTROLLER_BUTTON_PADDLE4: return \(left \|\| !separated\) \? 0x10 : 0;",
        )
        self.assertRegex(
            body,
            r"case SDL_CONTROLLER_BUTTON_PADDLE3: return \(right \|\| !separated\) \? 0x20 : 0;",
        )
        self.assertRegex(
            body,
            r"case SDL_CONTROLLER_BUTTON_PADDLE1: return \(right \|\| !separated\) \? 0x10 : 0;",
        )
        self.assertIn("return separated ? 0 : 0x20;", body)
        self.assertIn("return separated ? 0 : 0x10;", body)

    def test_start_pause_only_becomes_demo_action_in_attract(self):
        body = function_body(COOP_CPP, "uint16_t button_bits(")
        self.assertRegex(
            body,
            r"case SDL_CONTROLLER_BUTTON_START: return v2_ui_demo_active\.load\(\) \? 0x8000 : 0;",
        )
        self.assertRegex(body, r"case SDL_CONTROLLER_BUTTON_BACK:\s*return 0x1000;")

    def test_overlay_keeps_left_stick_gameplay_but_reserves_dpad_and_right_stick(self):
        body = function_body(COOP_CPP, "uint16_t dir_bits(")
        self.assertIn("(!overlay_open && p.dpad[0]) || y < -dz", body)
        self.assertIn("(!overlay_open && p.dpad[1]) || y >  dz", body)
        self.assertIn("(!overlay_open && p.dpad[2]) || x < -dz", body)
        self.assertIn("(!overlay_open && p.dpad[3]) || x >  dz", body)
        self.assertNotIn("p.rx", body)
        self.assertNotIn("p.ry", body)

    def test_controller_player_index_uses_registered_instance(self):
        body = function_body(COOP_CPP, "int v2_coop_pad_player_index(")
        self.assertIn("return pad_index((SDL_JoystickID)instance_id);", body)
        self.assertRegex(
            COOP_CPP,
            r"int pad_index\(SDL_JoystickID id\).*?for \(int i = 0; i < V2_COOP_MAX; i\+\+\) "
            r"if \(g_pads\[i\]\.gc && g_pads\[i\]\.id == id\) return i;",
        )


if __name__ == "__main__":
    unittest.main(verbosity=2)
