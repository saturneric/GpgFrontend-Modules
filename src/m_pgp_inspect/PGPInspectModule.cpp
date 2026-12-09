/**
 * Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
 *
 * This file is part of GpgFrontend.
 *
 * GpgFrontend is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * GpgFrontend is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
 *
 * The initial version of the source code is inherited from
 * the gpg4usb project, which is under GPL-3.0-or-later.
 *
 * All the source code of GpgFrontend was modified and released by
 * Saturneric <eric@bktus.com> starting on May 12, 2021.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */

#include <GFModule.h>

#include <GFSDKHostCommands.hpp>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QPointer>
#include <optional>

#include "GFModuleIdentity.h"
#include "GFModuleTr.h"
#include "GFModuleWipe.h"
#include "PGPInspectDialog.h"

namespace {

/// Spelled unqualified: lupdate misreads `gf::cmd::Meta kMeta{` in a class
/// body and warns about an unknown namespace.
using CommandMeta = gf::cmd::Meta;

/// The ceiling on what is read out of a tab. Past this, the menu entry stays
/// greyed out rather than making every menu opening pay for a packet walk.
constexpr qint64 kMaxInspectSize = 16LL * 1024 * 1024;

/// The current tab's document, or an invalid one when there is nothing to
/// show. A linear pass over at most kMaxInspectSize bytes that decrypts
/// nothing, but not cheap enough for every menu opening: see
/// CurrentTabHasStructure().
auto InspectCurrentTab() -> PGPInspectInput {
  auto bytes = PGPInspectCurrentTabBytes();
  const auto size = bytes.size();
  if (bytes.isEmpty() || size > kMaxInspectSize) {
    gf::sdk::WipeIfDetached(bytes);
    return {{}, size, {}};
  }
  // The tab may hold a secret key or a decrypted message: what was read is
  // not kept once it has been walked.
  auto document = PGPInspectBytes(bytes);
  gf::sdk::WipeIfDetached(bytes);
  return {std::move(document), size, {}};
}

/// The menu's answers, so a tab that did not change is not walked again.
PGPInspectStructureCache g_structure;

/// Whether the current tab holds a structure worth opening the window for.
auto CurrentTabHasStructure() -> bool {
  auto bytes = PGPInspectCurrentTabBytes();
  const bool has = !bytes.isEmpty() && bytes.size() <= kMaxInspectSize &&
                   g_structure.HasStructure(bytes, [](const QByteArray& b) {
                     return PGPInspectHasStructure(PGPInspectBytes(b));
                   });
  // As for the window: the tab may hold a secret, read only to be walked.
  gf::sdk::WipeIfDetached(bytes);
  return has;
}

/// The inspector window while it is open. One at a time, as the Host opens
/// a module's dialog: asked again, it shows the new input.
QPointer<PGPInspectDialog> g_inspector;
/// What the next inspector window shows, set just before it is opened.
std::optional<PGPInspectInput> g_pending;
/// Counts the times g_pending was set, so a failed open drops only its own.
quint64 g_pending_serial = 0;

/// Show @p input in the inspector, opening it if it is not open.
void ShowInspector(PGPInspectInput input) {
  if (!g_inspector.isNull()) {
    g_inspector->SetInput(std::move(input));
  } else {
    g_pending = std::move(input);
  }
  // A window that did not open leaves nothing waiting for the next one,
  // which may be opened some other way, for the current tab.
  const auto serial = ++g_pending_serial;
  const auto drop = [serial]() {
    if (serial == g_pending_serial) g_pending.reset();
  };
  // The dialog is the module's mount; the Host owns its frame, and raises
  // it when it is already open.
  const auto ticket = Commands().Invoke<gf::cmd::host::ViewOpen>(
      {gf::cmd::ViewRef{QStringLiteral(GF_MODULE_ID ".inspector")}},
      QCoreApplication::instance(), [drop](const auto& outcome) {
        if (!outcome.Ok()) drop();
      });
  if (!ticket.Ok()) drop();
}

/// The regular file a file browser context names, readable and within the
/// size the inspector reads; nullopt otherwise.
auto InspectableFile(const gf::cmd::CommandContext& ctx)
    -> std::optional<QString> {
  if (!ctx.file.has_value()) return std::nullopt;
  const QFileInfo info(ctx.file->path);
  if (!info.isFile() || info.size() <= 0 || info.size() > kMaxInspectSize) {
    return std::nullopt;
  }
  return info.absoluteFilePath();
}

/**
 * @brief The module's one action: show the current tab's packet structure.
 *
 * Enabled only when the tab holds something to show -- decided when the
 * menu opens, because what the current tab holds changes constantly and an
 * entry enabled over plain text promises a window with nothing in it.
 */
struct OpenInspector {
  static constexpr CommandMeta kMeta{
      GF_MODULE_ID ".open_inspector",
      GTrC::Noop("Open OpenPGP Structure Inspector"),
      GTrC::Noop("Show the packet structure of the current tab"),
      "",
      0,
      gf::cmd::kNeedsGuiThread};
  using Args = gf::cmd::Unit;
  using Result = gf::cmd::Unit;

  static auto State(const gf::cmd::CommandContext& /*ctx*/) -> uint32_t {
    return CurrentTabHasStructure()
               ? GF_CMD_STATE_ENABLED | GF_CMD_STATE_VISIBLE
               : GF_CMD_STATE_VISIBLE;
  }
};

auto DoOpenInspector(const gf::cmd::CommandContext& /*ctx*/,
                     const gf::cmd::Unit& /*args*/)
    -> gf::cmd::Outcome<gf::cmd::Unit> {
  ShowInspector(InspectCurrentTab());
  return gf::cmd::Outcome<gf::cmd::Unit>::Success({});
}

/**
 * @brief The same window, for a file chosen in the file browser.
 *
 * A binary OpenPGP file, a .gpg or a .sig, is one no text tab opens; this
 * is the way to see inside it. Offered for every file and enabled for those
 * whose first octets look like OpenPGP, decided from the first
 * kPGPInspectProbeSize of them alone: the menu asks on every right-click.
 */
struct InspectFile {
  static constexpr CommandMeta kMeta{
      GF_MODULE_ID ".inspect_file",
      GTrC::Noop("Inspect OpenPGP Structure"),
      GTrC::Noop("Show the packet structure of this file"),
      "",
      0,
      gf::cmd::kNeedsGuiThread};
  using Args = gf::cmd::Unit;
  using Result = gf::cmd::Unit;

  static auto State(const gf::cmd::CommandContext& ctx) -> uint32_t {
    if (!ctx.file.has_value()) return 0U;
    const auto path = InspectableFile(ctx);
    if (!path.has_value()) return GF_CMD_STATE_VISIBLE;
    QFile file(*path);
    const bool looks =
        file.open(QIODevice::ReadOnly) &&
        PGPInspectLooksLikeOpenPgp(file.read(kPGPInspectProbeSize));
    return looks ? GF_CMD_STATE_ENABLED | GF_CMD_STATE_VISIBLE
                 : GF_CMD_STATE_VISIBLE;
  }
};

auto DoInspectFile(const gf::cmd::CommandContext& ctx,
                   const gf::cmd::Unit& /*args*/)
    -> gf::cmd::Outcome<gf::cmd::Unit> {
  using R = gf::cmd::Outcome<gf::cmd::Unit>;
  const auto path = InspectableFile(ctx);
  if (!path.has_value()) return R::Failure(GF_CMD_E_DISABLED, {});

  // Read again, whole: the file may have changed since the menu opened.
  QFile file(*path);
  if (!file.open(QIODevice::ReadOnly)) {
    Commands().Invoke<gf::cmd::host::AppMessage>(
        {gf::cmd::host::AppMessage::Severity::kWarning,
         GTrC::tr("OpenPGP Structure"),
         GTrC::tr("The file could not be read: %1").arg(file.errorString())});
    return R::Failure(GF_CMD_E_FAILED, file.errorString());
  }
  auto bytes = file.read(kMaxInspectSize + 1);
  const auto size = bytes.size();
  if (size > kMaxInspectSize) {
    gf::sdk::WipeIfDetached(bytes);
    return R::Failure(GF_CMD_E_DISABLED, {});
  }
  // As for the current tab: what was read goes once it has been walked.
  auto document = PGPInspectBytes(bytes);
  gf::sdk::WipeIfDetached(bytes);
  ShowInspector({std::move(document), size, QFileInfo(*path).fileName()});
  return R::Success({});
}

}  // namespace

auto OnActivate() -> GFResult {
  // The inspector, built from the current tab each time it is opened. Where
  // it is offered is ui/main.lua's business.
  const bool ok = gf::ui::RegisterNativeWidget<PGPInspectDialog>(
      "inspector",
      {GTrC::Noop("OpenPGP Structure"), "", "", "", ":/icons/magnifier.png",
       1200, 660},
      [](const QCborMap& /*args*/) {
        // What the command asked for; the current tab when the window was
        // opened some other way.
        auto input =
            g_pending.has_value() ? std::move(*g_pending) : InspectCurrentTab();
        g_pending.reset();
        auto* dialog = new PGPInspectDialog(std::move(input));
        g_inspector = dialog;
        return dialog;
      });
  return ok ? GFResult::Ok()
            : GFResult::Fail("the inspector widget was not registered");
}

// The module's whole framework surface: what it provides, what runs at each
// lifecycle point, and one forwarder to the runtime that implements all of
// it. Everything above is business logic.
const std::array<gf::cmd::Binding, 2> kCommands = {
    gf::cmd::Bind<OpenInspector, &DoOpenInspector>(),
    gf::cmd::Bind<InspectFile, &DoInspectFile>(),
};

const GFModuleHooks kHooks = {
    sizeof(GFModuleHooks),
    GF_MODULE_ID,
    GF_MODULE_VERSION,
    GF_MODULE_TRANSLATION_CONTEXT,
    &OnActivate,
    nullptr,  // the Host withdraws the command, widget and script itself
    nullptr,
    nullptr,  // no events
    0,
    kCommands.data(),
    kCommands.size(),
};

extern "C" GF_MODULE_EXPORT auto GFModuleGetApi(uint32_t abi)
    -> const GFModuleApi* {
  return GFModuleRuntimeGetApi(abi, &kHooks);
}
