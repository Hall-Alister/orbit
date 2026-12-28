import unittest

from check_wasm_browser_smoke import StartupParser


def parse(html):
    parser = StartupParser()
    parser.feed(html)
    return parser


class StartupParserTests(unittest.TestCase):
    def test_accepts_loaded_qt_screen_with_shadow_host(self):
        parser = parse(
            '<figure id="qtspinner" style="display: none"></figure>'
            '<div id="screen" style="display: block">'
            '<div id="qt-shadow-container"></div></div>'
        )
        self.assertTrue(parser.spinner_hidden)
        self.assertTrue(parser.screen_visible)
        self.assertTrue(parser.shadow_host_inside_screen)

    def test_rejects_visible_loading_spinner(self):
        parser = parse(
            '<figure id="qtspinner" style="display: block"></figure>'
            '<div id="screen" style="display: block">'
            '<div id="qt-shadow-container"></div></div>'
        )
        self.assertFalse(parser.spinner_hidden)

    def test_rejects_hidden_screen(self):
        parser = parse(
            '<figure id="qtspinner" style="display: none"></figure>'
            '<div id="screen" style="display: none">'
            '<div id="qt-shadow-container"></div></div>'
        )
        self.assertFalse(parser.screen_visible)

    def test_shadow_host_must_be_inside_screen_container(self):
        parser = parse(
            '<div id="screen" style="display: block"></div>'
            '<div id="qt-shadow-container"></div>'
        )
        self.assertFalse(parser.shadow_host_inside_screen)

    def test_nested_elements_do_not_end_screen_tracking_early(self):
        parser = parse(
            '<div id="screen" style="display: block">'
            '<div><section><div id="qt-shadow-container"></div></section></div>'
            '</div>'
        )
        self.assertTrue(parser.shadow_host_inside_screen)


if __name__ == "__main__":
    unittest.main()
