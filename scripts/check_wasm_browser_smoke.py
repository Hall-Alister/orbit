#!/usr/bin/env python3
"""Validate Qt WebAssembly startup in headless Chrome.

Qt renders its application surface inside a shadow root, which Chrome's
serialized outer DOM does not expose. Check the generated shadow host instead
of incorrectly requiring a light-DOM canvas element.
"""

from html.parser import HTMLParser
from pathlib import Path
import sys


class StartupParser(HTMLParser):
    def __init__(self):
        super().__init__()
        self.stack = []
        self.screen_depth = None
        self.screen_tag = None
        self.screen_visible = False
        self.spinner_hidden = False
        self.shadow_host_inside_screen = False
        self.shadow_host_count = 0

    @staticmethod
    def style_display(style):
        for declaration in (style or "").split(";"):
            key, separator, value = declaration.partition(":")
            if separator and key.strip().lower() == "display":
                return value.strip().lower()
        return None

    def handle_starttag(self, tag, attrs):
        attributes = dict(attrs)
        element_id = attributes.get("id")
        display = self.style_display(attributes.get("style"))

        if element_id == "qtspinner":
            self.spinner_hidden = display == "none"

        if element_id == "screen":
            self.screen_depth = len(self.stack)
            self.screen_tag = tag.lower()
            self.screen_visible = display == "block"

        if element_id == "qt-shadow-container":
            self.shadow_host_count += 1
            if self.screen_depth is not None:
                self.shadow_host_inside_screen = True

        if tag.lower() not in {
            "area", "base", "br", "col", "embed", "hr", "img", "input",
            "link", "meta", "param", "source", "track", "wbr",
        }:
            self.stack.append(tag.lower())

    def handle_endtag(self, tag):
        tag = tag.lower()
        if self.screen_tag == tag and self.screen_depth == len(self.stack) - 1:
            self.screen_depth = None
            self.screen_tag = None
        for index in range(len(self.stack) - 1, -1, -1):
            if self.stack[index] == tag:
                del self.stack[index:]
                break


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage: check_wasm_browser_smoke.py <chrome-dump-dom.html>")

    html = Path(sys.argv[1]).read_text(encoding="utf-8", errors="replace")
    parser = StartupParser()
    parser.feed(html)

    checks = {
        "Qt loading spinner hidden": parser.spinner_hidden,
        "Qt screen container visible": parser.screen_visible,
        "Qt rendering shadow host created inside screen": parser.shadow_host_inside_screen,
    }
    print(f"Qt shadow hosts found in DOM: {parser.shadow_host_count}")
    for label, passed in checks.items():
        print(f'{"PASS" if passed else "FAIL"}: {label}')

    if not all(checks.values()):
        raise SystemExit("Qt WebAssembly application did not reach its rendered state.")


if __name__ == "__main__":
    main()
