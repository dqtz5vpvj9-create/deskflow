/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/MacShortcutTranslator.h"

#include <algorithm>

namespace deskflow::server {

void MacShortcutTranslator::reset()
{
  m_mode = SuperMode::Idle;
  m_superSawOtherKey = false;
  m_activeModKey = kKeyNone;
  m_activeModButton = 0;
  m_lastNonSuperMask = 0;
  m_heldSupers.clear();
  m_activeKeyRemaps.clear();
}

bool MacShortcutTranslator::isSuperKey(KeyID id)
{
  return id == kKeySuper_L || id == kKeySuper_R;
}

bool MacShortcutTranslator::isDeferSafeModifier(KeyID id)
{
  switch (id) {
  case kKeyShift_L:
  case kKeyShift_R:
  case kKeyCapsLock:
  case kKeyNumLock:
  case kKeyScrollLock:
    return true;
  default:
    return false;
  }
}

bool MacShortcutTranslator::isOtherCommandModifier(KeyID id)
{
  switch (id) {
  case kKeyControl_L:
  case kKeyControl_R:
  case kKeyAlt_L:
  case kKeyAlt_R:
  case kKeyAltGr:
  case kKeyMeta_L:
  case kKeyMeta_R:
    return true;
  default:
    return false;
  }
}

KeyID MacShortcutTranslator::toLowerAscii(KeyID id)
{
  if (id >= 'A' && id <= 'Z') {
    return id + ('a' - 'A');
  }
  return id;
}

MacShortcutTranslator::ShortcutMatch MacShortcutTranslator::matchShortcut(KeyID id, KeyModifierMask mask)
{
  ShortcutMatch result;
  result.mappedKey = id;
  result.mappedMask = mask;

  // Keep combinations with Control, Alt, or AltGr (e.g. Ctrl+Win+Left/Right virtual desktop switch) untouched.
  if ((mask & (KeyModifierControl | KeyModifierAlt | KeyModifierAltGr)) != 0) {
    result.targetMode = SuperMode::PassthroughWin;
    return result;
  }

  const bool hasShift = (mask & KeyModifierShift) != 0;
  const KeyID lower = toLowerAscii(id);
  const KeyModifierMask baseWithoutSuper = mask & ~KeyModifierSuper;

  // Cmd+Q -> Alt+F4 (Quit application)
  if (!hasShift && lower == 'q') {
    result.targetMode = SuperMode::ActiveAlt;
    result.mappedKey = kKeyF4;
    result.mappedMask = baseWithoutSuper | KeyModifierAlt;
    return result;
  }

  // Cmd+Shift+Z -> Ctrl+Y (universal Windows Redo)
  if (hasShift && lower == 'z') {
    result.targetMode = SuperMode::ActiveCtrl;
    result.mappedKey = 'y';
    result.mappedMask = (baseWithoutSuper & ~KeyModifierShift) | KeyModifierControl;
    return result;
  }

  // Cmd+S -> Ctrl+S (Save), while preserving Cmd+Shift+S -> Win+Shift+S (Snipping Tool).
  if (!hasShift && lower == 's') {
    result.targetMode = SuperMode::ActiveCtrl;
    result.mappedKey = id;
    result.mappedMask = baseWithoutSuper | KeyModifierControl;
    return result;
  }

  // Common Mac Command shortcuts mapped to Windows Ctrl equivalents.
  // Intentionally omits E (Win+E Explorer), D (Win+D Desktop), R (Win+R Run),
  // I (Win+I Settings), M (Win+M Minimize), H (Win+H), G (Win+G), arrows (Snap),
  // Tab (Task View), Space (Input switcher), and '.' (Emoji picker).
  switch (lower) {
  case 'a':
  case 'b':
  case 'c':
  case 'f':
  case 'j':
  case 'k':
  case 'l':
  case 'n':
  case 'o':
  case 'p':
  case 't':
  case 'u':
  case 'v':
  case 'w':
  case 'x':
  case 'y':
  case 'z':
  case '/':
  case '?':
  case '[':
  case '{':
  case ']':
  case '}':
  case ',':
  case '=':
  case '+':
  case '-':
  case '_':
  case '0':
  case kKeyKP_Add:
  case kKeyKP_Subtract:
  case kKeyKP_0:
    result.targetMode = SuperMode::ActiveCtrl;
    result.mappedKey = id;
    result.mappedMask = baseWithoutSuper | KeyModifierControl;
    return result;
  default:
    break;
  }

  result.targetMode = SuperMode::PassthroughWin;
  return result;
}

KeyModifierMask MacShortcutTranslator::effectiveMask(KeyModifierMask mask) const
{
  if (m_heldSupers.empty()) {
    return mask;
  }

  const KeyModifierMask withoutSuper = mask & ~KeyModifierSuper;
  switch (m_mode) {
  case SuperMode::Pending:
    return withoutSuper;
  case SuperMode::ActiveCtrl:
    return withoutSuper | KeyModifierControl;
  case SuperMode::ActiveAlt:
    return withoutSuper | KeyModifierAlt;
  case SuperMode::PassthroughWin:
  case SuperMode::Idle:
    return mask;
  }
  return mask;
}

void MacShortcutTranslator::ensureSuperMode(SuperMode target, KeyModifierMask nonSuperMods, Sink &sink)
{
  if (m_mode == target) {
    return;
  }

  if (m_activeModKey != kKeyNone) {
    sink.keyUp(m_activeModKey, nonSuperMods, m_activeModButton);
    m_activeModKey = kKeyNone;
    m_activeModButton = 0;
  }

  if (target == SuperMode::Idle || target == SuperMode::Pending || m_heldSupers.empty()) {
    m_mode = target;
    return;
  }

  const HeldSuper &primary = m_heldSupers.front();
  const bool isRight = (primary.id == kKeySuper_R);
  KeyID modKey = primary.id;
  KeyModifierMask modBit = KeyModifierSuper;

  if (target == SuperMode::ActiveCtrl) {
    modKey = isRight ? kKeyControl_R : kKeyControl_L;
    modBit = KeyModifierControl;
  } else if (target == SuperMode::ActiveAlt) {
    modKey = isRight ? kKeyAlt_R : kKeyAlt_L;
    modBit = KeyModifierAlt;
  }

  m_activeModKey = modKey;
  m_activeModButton = primary.button;
  m_mode = target;
  sink.keyDown(modKey, nonSuperMods | modBit, m_activeModButton, "");
}

void MacShortcutTranslator::onKeyDown(
    KeyID id, KeyModifierMask mask, KeyButton button, const std::string &lang, Sink &sink
)
{
  const KeyModifierMask nonSuperMods = mask & ~KeyModifierSuper;
  m_lastNonSuperMask = nonSuperMods;

  if (isSuperKey(id)) {
    const auto it = std::ranges::find_if(m_heldSupers, [button](const HeldSuper &s) { return s.button == button; });
    if (it != m_heldSupers.end()) {
      // Duplicate keyDown for already-held Super button; treat as repeat.
      onKeyRepeat(id, mask, 1, button, lang, sink);
      return;
    }

    const bool wasEmpty = m_heldSupers.empty();
    m_heldSupers.push_back(HeldSuper{id, mask, button, lang});

    if (wasEmpty) {
      if ((nonSuperMods & (KeyModifierControl | KeyModifierAlt | KeyModifierAltGr)) != 0) {
        m_superSawOtherKey = true;
        ensureSuperMode(SuperMode::PassthroughWin, nonSuperMods, sink);
      } else {
        m_mode = SuperMode::Pending;
        m_superSawOtherKey = false;
      }
    }
    return;
  }

  if (m_heldSupers.empty()) {
    sink.keyDown(id, mask, button, lang);
    return;
  }

  m_superSawOtherKey = true;

  if (isDeferSafeModifier(id)) {
    sink.keyDown(id, effectiveMask(mask), button, lang);
    return;
  }

  if (isOtherCommandModifier(id)) {
    if (m_mode == SuperMode::Pending) {
      ensureSuperMode(SuperMode::PassthroughWin, nonSuperMods, sink);
    }
    sink.keyDown(id, effectiveMask(mask), button, lang);
    return;
  }

  const ShortcutMatch match = matchShortcut(id, mask | KeyModifierSuper);
  if (match.targetMode == SuperMode::ActiveCtrl || match.targetMode == SuperMode::ActiveAlt) {
    ensureSuperMode(match.targetMode, nonSuperMods, sink);
    m_activeKeyRemaps[button] = RemappedKey{match.mappedKey, match.mappedMask};
    sink.keyDown(match.mappedKey, match.mappedMask, button, lang);
    return;
  }

  ensureSuperMode(SuperMode::PassthroughWin, nonSuperMods, sink);
  sink.keyDown(id, nonSuperMods | KeyModifierSuper, button, lang);
}

void MacShortcutTranslator::onKeyRepeat(
    KeyID id, KeyModifierMask mask, int32_t count, KeyButton button, const std::string &lang, Sink &sink
)
{
  const KeyModifierMask nonSuperMods = mask & ~KeyModifierSuper;
  m_lastNonSuperMask = nonSuperMods;

  if (isSuperKey(id) && !m_heldSupers.empty()) {
    if (m_mode == SuperMode::Pending) {
      return;
    }
    if (m_activeModKey != kKeyNone) {
      sink.keyRepeat(m_activeModKey, effectiveMask(mask), count, m_activeModButton, lang);
    }
    return;
  }

  if (const auto it = m_activeKeyRemaps.find(button); it != m_activeKeyRemaps.end()) {
    sink.keyRepeat(it->second.key, it->second.mask, count, button, lang);
    return;
  }

  sink.keyRepeat(id, effectiveMask(mask), count, button, lang);
}

void MacShortcutTranslator::onKeyUp(KeyID id, KeyModifierMask mask, KeyButton button, Sink &sink)
{
  const KeyModifierMask nonSuperMods = mask & ~KeyModifierSuper;
  m_lastNonSuperMask = nonSuperMods;

  if (const auto it = std::ranges::find_if(m_heldSupers, [button](const HeldSuper &s) { return s.button == button; });
      it != m_heldSupers.end()) {
    const HeldSuper released = *it;
    const bool wasActiveModButton = (m_activeModButton == released.button && m_activeModKey != kKeyNone);
    m_heldSupers.erase(it);

    if (!m_heldSupers.empty()) {
      if (wasActiveModButton) {
        const SuperMode currentMode = m_mode;
        sink.keyUp(m_activeModKey, nonSuperMods, m_activeModButton);
        m_activeModKey = kKeyNone;
        m_activeModButton = 0;
        m_mode = SuperMode::Pending;
        ensureSuperMode(currentMode, nonSuperMods, sink);
      }
      return;
    }

    if (m_mode == SuperMode::Pending && !m_superSawOtherKey) {
      sink.keyDown(released.id, nonSuperMods | KeyModifierSuper, released.button, released.lang);
      sink.keyUp(released.id, nonSuperMods, released.button);
    } else if (m_activeModKey != kKeyNone) {
      sink.keyUp(m_activeModKey, nonSuperMods, m_activeModButton);
      m_activeModKey = kKeyNone;
      m_activeModButton = 0;
    }

    m_mode = SuperMode::Idle;
    m_superSawOtherKey = false;
    return;
  }

  if (const auto it = m_activeKeyRemaps.find(button); it != m_activeKeyRemaps.end()) {
    const KeyID mappedKey = it->second.key;
    m_activeKeyRemaps.erase(it);
    sink.keyUp(mappedKey, effectiveMask(mask), button);
    return;
  }

  sink.keyUp(id, effectiveMask(mask), button);
}

void MacShortcutTranslator::onPointerAction(Sink &sink)
{
  if (m_mode == SuperMode::Pending && !m_heldSupers.empty()) {
    m_superSawOtherKey = true;
    ensureSuperMode(SuperMode::ActiveCtrl, m_lastNonSuperMask, sink);
  }
}

} // namespace deskflow::server
