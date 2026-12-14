-- SPDX-License-Identifier: GPL-3.0-or-later
-- E-mail: where it is offered.
--
-- The message view is the module's own widget, mounted for every document of
-- type "email" and for .eml files, which the Host opens and saves itself.
-- The settings page and the Mailbox are the module's too. Titles belong to
-- the commands.

local new_message = commands.get("com.bktus.gpgfrontend.module.email.new_message")
local open_mailbox = commands.get("com.bktus.gpgfrontend.module.email.open_mailbox")

ui.mount {
  id = "editor",
  anchor = ui.anchor.editor {
    document_type = "email",
    extensions = { "eml" },
    -- The message has its own headers and attachments to show; the Status
    -- Panel starts as a bar here and opens on a new result.
    compact_status = true,
  },
  widget = native.factory("editor"),
}

ui.mount {
  id = "settings",
  anchor = ui.anchor.settings { section = "features" },
  widget = native.widget("settings"),
}

-- After the editor: the Mailbox borrows its document type's operations, so
-- the Operations menu decrypts and verifies the message selected in it.
ui.mount {
  id = "mailbox",
  anchor = ui.anchor.page { crypto_type = "email", compact_status = true },
  widget = native.widget("mailbox"),
}

ui.action {
  id = "new",
  anchor = ui.anchor("main.menu.file.workspace"),
  command = new_message,
  icon = ":/icons/email.png",
}

ui.action {
  id = "mailbox",
  anchor = ui.anchor("main.menu.file.workspace"),
  command = open_mailbox,
  icon = ":/icons/inbox.png",
  -- Opens the Mailbox, or brings it to the front.
  shortcut = "Ctrl+Alt+M",
}
