# SPDX-License-Identifier: GPL-3.0-or-later
"""Install the ZX Spectrum command in an existing KoraCLI session."""

import kora


def install():
    if not any(name.lower() == "emulators" for name, _, _ in kora.assigns()):
        kora.assign("emulators", "sys:emulators")

    @kora.cmd.register
    def gozx(*args):
        kora.run("emulators:zx/gozx", *args, background=True, report=True)
