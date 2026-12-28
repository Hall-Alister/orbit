import unittest

from check_wasm_browser_smoke import StartupParser


def parse(html):
    parser = StartupParser()
    parser.feed(html)
    return parser


class StartupParserTests(unittest.TestCase):
    def test_accepts_loaded_qt_screen_with_canvas(self):
        parser = parse(
            '<figure id="qtspinner" style="display: none"></figure>'
            '<div id="screen" style="display: block"><canvas></canvas></div>'
        )
        self.assertTrue(parser.spinner_hidden)
        self.assertTrue(parser.screen_visible)
        self.assertTrue(parser.canvas_inside_screen)

    def test_rejects_visible_loading_spinner(self):
        parser = parse(
            '<figure id="qtspinner" style="display: block"></figure>'
            '<div id="screen" style="display: block"><canvas></canvas></div>'
        )
        self.assertFalse(parser.spinner_hidden)

    def test_rejects_hidden_screen(self):
        parser = parse(
            '<figure id="qtspinner" style="display: none"></figure>'
            '<div id="screen" style="display: none"><canvas></canvas></div>'
        )
        self.assertFalse(parser.screen_visible)

    def test_canvas_must_be_inside_screen_container(self):
        parser = parse(
            '<figure id="qtspinner" style="display: none"></figure>'
            '<div id="screen" style="display: block"></div>'
            '<canvas></canvas>'
        )
        self.assertFalse(parser.canvas_inside_screen)

    def test_nested_elements_do_not_end_screen_tracking_early(self):
        parser = parse(
            '<div id="screen" style="display: block">'
            '<div><section><canvas></canvas></section></div>'
            '</div>'
            '<canvas></canvas>'
        )
        self.assertTrue(parser.canvas_inside_screen)


if __name__ == "__main__":
    unittest.main()
