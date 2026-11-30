/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/KeyTypes.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace deskflow::server {

//! Translates common macOS Command shortcuts to Windows Ctrl/Alt equivalents
//! while keeping native Ctrl shortcuts and unmapped Super (Win) shortcuts intact.
class MacShortcutTranslator
{
public:
  class Sink
  {
  public:
    virtual ~Sink() = default;
    virtual void keyDown(KeyID id, KeyModifierMask mask, KeyButton button, const std::string &lang) = 0;
    virtual void
    keyRepeat(KeyID id, KeyModifierMask mask, int32_t count, KeyButton button, const std::string &lang) = 0;
    virtual void keyUp(KeyID id, KeyModifierMask mask, KeyButton button) = 0;
  };

  void reset();

  void onKeyDown(KeyID id, KeyModifierMask mask, KeyButton button, const std::string &lang, Sink &sink);
  void
  onKeyRepeat(KeyID id, KeyModifierMask mask, int32_t count, KeyButton button, const std::string &lang, Sink &sink);
  void onKeyUp(KeyID id, KeyModifierMask mask, KeyButton button, Sink &sink);

  //! Materializes deferred Super as Ctrl before pointer clicks/scrolls
  //! (Cmd+Click / Cmd+Wheel -> Ctrl+Click / Ctrl+Wheel).
  void onPointerAction(Sink &sink);

  bool hasHeldSuper() const
  {
    return !m_heldSupers.empty();
  }

private:
  enum class SuperMode
  {
    Idle,
    Pending,
    PassthroughWin,
    ActiveCtrl,
    ActiveAlt
  };

  struct HeldSuper
  {
    KeyID id = kKeyNone;
    KeyModifierMask mask = 0;
    KeyButton button = 0;
    std::string lang;
  };

  struct RemappedKey
  {
    KeyID key = kKeyNone;
    KeyModifierMask mask = 0;
  };

  struct ShortcutMatch
  {
    SuperMode targetMode = SuperMode::PassthroughWin;
    KeyID mappedKey = kKeyNone;
    KeyModifierMask mappedMask = 0;
  };

  static bool isSuperKey(KeyID id);
  static bool isDeferSafeModifier(KeyID id);
  static bool isOtherCommandModifier(KeyID id);
  static KeyID toLowerAscii(KeyID id);
  static ShortcutMatch matchShortcut(KeyID id, KeyModifierMask mask);

  KeyModifierMask effectiveMask(KeyModifierMask mask) const;
  void ensureSuperMode(SuperMode target, KeyModifierMask nonSuperMods, Sink &sink);

  SuperMode m_mode = SuperMode::Idle;
  bool m_superSawOtherKey = false;
  KeyID m_activeModKey = kKeyNone;
  KeyButton m_activeModButton = 0;
  KeyModifierMask m_lastNonSuperMask = 0;
  std::vector<HeldSuper> m_heldSupers;
  std::unordered_map<KeyButton, RemappedKey> m_activeKeyRemaps;
};

} // namespace deskflow::server
