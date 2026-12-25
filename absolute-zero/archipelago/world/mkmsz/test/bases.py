from test.bases import WorldTestBase

from .. import data
from ..world import SubZeroWorld


class SubZeroTestBase(WorldTestBase):
    game = data.GAME
    world: SubZeroWorld
