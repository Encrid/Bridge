# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import shared

TOOLCHAIN = '.toolchain/toolchain.toml:'


def place_of(entry):
    return shared.ORIGIN.get(id(entry), '.toolchain/project.toml:1')
