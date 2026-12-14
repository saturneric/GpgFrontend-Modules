-- SPDX-License-Identifier: GPL-3.0-or-later
-- OpenPGP structure inspector: where it is offered.
--
-- What the entry does, what it is called and when it is enabled all belong
-- to the module's command; this file only places it. The dialog is the
-- module's own widget, in a frame the Host owns.

local open = commands.get("com.bktus.gpgfrontend.module.pgp_inspect.open_inspector")

ui.mount {
  id = "inspector",
  anchor = ui.anchor.dialog {},
  widget = native.widget("inspector"),
}

ui.action { id = "menu", anchor = ui.anchor("main.menu.advanced"), command = open }
ui.action { id = "context", anchor = ui.anchor("editor.context"), command = open }

-- A binary .gpg or .sig opens in no text tab; from the file browser it can
-- still be inspected. Enabled by the command, from the file's first octets.
ui.action {
  id = "file",
  anchor = ui.anchor("file.context"),
  command = commands.get("com.bktus.gpgfrontend.module.pgp_inspect.inspect_file"),
}
