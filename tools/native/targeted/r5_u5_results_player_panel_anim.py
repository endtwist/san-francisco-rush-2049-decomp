"""Seeds for results_player_panel_anim (0x80100564): see r5_u5_results.py."""
from r5_u5_results import *      # noqa: F401,F403
from r5_u5_results import TEMPLATE_PANEL, seeds_panel

TEMPLATE = TEMPLATE_PANEL


def seeds(D):
    return seeds_panel(D)
