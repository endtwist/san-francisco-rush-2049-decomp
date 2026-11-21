"""Seeds for game_results_exit (0x800FFDE8): see r5_u5_results.py."""
from r5_u5_results import *      # noqa: F401,F403
from r5_u5_results import TEMPLATE_EXIT, seeds_exit

TEMPLATE = TEMPLATE_EXIT


def seeds(D):
    return seeds_exit(D)
