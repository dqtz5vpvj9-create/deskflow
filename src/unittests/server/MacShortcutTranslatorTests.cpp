/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "MacShortcutTranslatorTests.h"

#include "server/MacShortcutTranslator.h"

#include <string>
#include <vector>

namespace {

using deskflow::server::MacShortcutTranslator;

struct RecordedEvent
{
  enum class Type
  {
    Down,
    Repeat,
    Up
  };

  Type type;
  KeyID id;
  KeyModifierMask mask;
  KeyButton button;
  int32_t count = 1;

  bool operator==(const RecordedEvent &other) const = default;
};

class RecordingSink final : public MacShortcutTranslator::Sink
{
public:
  void keyDown(KeyID id, KeyModifierMask mask, KeyButton button, const std::string &) override
  {
    events.push_back(RecordedEvent{RecordedEvent::Type::Down, id, mask, button, 1});
  }

  void keyRepeat(KeyID id, KeyModifierMask mask, int32_t count, KeyButton button, const std::string &) override
  {
    events.push_back(RecordedEvent{RecordedEvent::Type::Repeat, id, mask, button, count});
  }

  void keyUp(KeyID id, KeyModifierMask mask, KeyButton button) override
  {
    events.push_back(RecordedEvent{RecordedEvent::Type::Up, id, mask, button, 1});
  }

  std::vector<RecordedEvent> events;
};

constexpr KeyButton kBtnSuperL = 55;
constexpr KeyButton kBtnShiftL = 56;
constexpr KeyButton kBtnCtrlL = 59;
constexpr KeyButton kBtnC = 8;
constexpr KeyButton kBtnE = 14;
constexpr KeyButton kBtnL = 37;
constexpr KeyButton kBtnQ = 12;
constexpr KeyButton kBtnS = 1;
constexpr KeyButton kBtnT = 17;
constexpr KeyButton kBtnV = 9;
constexpr KeyButton kBtnZ = 6;

} // namespace

void MacShortcutTranslatorTests::cmdCopyMapsToCtrlCopy()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  QVERIFY(sink.events.empty());

  translator.onKeyDown('c', KeyModifierSuper, kBtnC, "en", sink);
  translator.onKeyUp('c', KeyModifierSuper, kBtnC, sink);
  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeyControl_L, KeyModifierControl, kBtnSuperL, 1},
      {RecordedEvent::Type::Down, 'c', KeyModifierControl, kBtnC, 1},
      {RecordedEvent::Type::Up, 'c', KeyModifierControl, kBtnC, 1},
      {RecordedEvent::Type::Up, kKeyControl_L, 0, kBtnSuperL, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::cmdTapOpensStartMenu()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  QVERIFY(sink.events.empty());

  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeySuper_L, KeyModifierSuper, kBtnSuperL, 1},
      {RecordedEvent::Type::Up, kKeySuper_L, 0, kBtnSuperL, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::ctrlCopyPassesThroughUnchanged()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeyControl_L, KeyModifierControl, kBtnCtrlL, "en", sink);
  translator.onKeyDown('c', KeyModifierControl, kBtnC, "en", sink);
  translator.onKeyUp('c', KeyModifierControl, kBtnC, sink);
  translator.onKeyUp(kKeyControl_L, 0, kBtnCtrlL, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeyControl_L, KeyModifierControl, kBtnCtrlL, 1},
      {RecordedEvent::Type::Down, 'c', KeyModifierControl, kBtnC, 1},
      {RecordedEvent::Type::Up, 'c', KeyModifierControl, kBtnC, 1},
      {RecordedEvent::Type::Up, kKeyControl_L, 0, kBtnCtrlL, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::cmdShiftZMapsToCtrlY()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  translator.onKeyDown(kKeyShift_L, KeyModifierSuper | KeyModifierShift, kBtnShiftL, "en", sink);
  translator.onKeyDown('Z', KeyModifierSuper | KeyModifierShift, kBtnZ, "en", sink);
  translator.onKeyUp('Z', KeyModifierSuper | KeyModifierShift, kBtnZ, sink);
  translator.onKeyUp(kKeyShift_L, KeyModifierSuper, kBtnShiftL, sink);
  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeyShift_L, KeyModifierShift, kBtnShiftL, 1},
      {RecordedEvent::Type::Down, kKeyControl_L, KeyModifierShift | KeyModifierControl, kBtnSuperL, 1},
      {RecordedEvent::Type::Down, 'y', KeyModifierControl, kBtnZ, 1},
      {RecordedEvent::Type::Up, 'y', KeyModifierShift | KeyModifierControl, kBtnZ, 1},
      {RecordedEvent::Type::Up, kKeyShift_L, KeyModifierControl, kBtnShiftL, 1},
      {RecordedEvent::Type::Up, kKeyControl_L, 0, kBtnSuperL, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::cmdShiftSTriggersWinSnippingTool()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  translator.onKeyDown(kKeyShift_L, KeyModifierSuper | KeyModifierShift, kBtnShiftL, "en", sink);
  translator.onKeyDown('S', KeyModifierSuper | KeyModifierShift, kBtnS, "en", sink);
  translator.onKeyUp('S', KeyModifierSuper | KeyModifierShift, kBtnS, sink);
  translator.onKeyUp(kKeyShift_L, KeyModifierSuper, kBtnShiftL, sink);
  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeyShift_L, KeyModifierShift, kBtnShiftL, 1},
      {RecordedEvent::Type::Down, kKeySuper_L, KeyModifierShift | KeyModifierSuper, kBtnSuperL, 1},
      {RecordedEvent::Type::Down, 'S', KeyModifierShift | KeyModifierSuper, kBtnS, 1},
      {RecordedEvent::Type::Up, 'S', KeyModifierShift | KeyModifierSuper, kBtnS, 1},
      {RecordedEvent::Type::Up, kKeyShift_L, KeyModifierSuper, kBtnShiftL, 1},
      {RecordedEvent::Type::Up, kKeySuper_L, 0, kBtnSuperL, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::cmdSMapsToCtrlS()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  translator.onKeyDown('s', KeyModifierSuper, kBtnS, "en", sink);
  translator.onKeyUp('s', KeyModifierSuper, kBtnS, sink);
  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeyControl_L, KeyModifierControl, kBtnSuperL, 1},
      {RecordedEvent::Type::Down, 's', KeyModifierControl, kBtnS, 1},
      {RecordedEvent::Type::Up, 's', KeyModifierControl, kBtnS, 1},
      {RecordedEvent::Type::Up, kKeyControl_L, 0, kBtnSuperL, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::cmdShiftTMapsToCtrlShiftT()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  translator.onKeyDown(kKeyShift_L, KeyModifierSuper | KeyModifierShift, kBtnShiftL, "en", sink);
  translator.onKeyDown('T', KeyModifierSuper | KeyModifierShift, kBtnT, "en", sink);
  translator.onKeyUp('T', KeyModifierSuper | KeyModifierShift, kBtnT, sink);
  translator.onKeyUp(kKeyShift_L, KeyModifierSuper, kBtnShiftL, sink);
  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeyShift_L, KeyModifierShift, kBtnShiftL, 1},
      {RecordedEvent::Type::Down, kKeyControl_L, KeyModifierShift | KeyModifierControl, kBtnSuperL, 1},
      {RecordedEvent::Type::Down, 'T', KeyModifierShift | KeyModifierControl, kBtnT, 1},
      {RecordedEvent::Type::Up, 'T', KeyModifierShift | KeyModifierControl, kBtnT, 1},
      {RecordedEvent::Type::Up, kKeyShift_L, KeyModifierControl, kBtnShiftL, 1},
      {RecordedEvent::Type::Up, kKeyControl_L, 0, kBtnSuperL, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::cmdQMapsToAltF4()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  translator.onKeyDown('q', KeyModifierSuper, kBtnQ, "en", sink);
  translator.onKeyUp('q', KeyModifierSuper, kBtnQ, sink);
  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeyAlt_L, KeyModifierAlt, kBtnSuperL, 1},
      {RecordedEvent::Type::Down, kKeyF4, KeyModifierAlt, kBtnQ, 1},
      {RecordedEvent::Type::Up, kKeyF4, KeyModifierAlt, kBtnQ, 1},
      {RecordedEvent::Type::Up, kKeyAlt_L, 0, kBtnSuperL, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::cmdLRemapsWithoutSendingSuper()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  translator.onKeyDown('l', KeyModifierSuper, kBtnL, "en", sink);
  translator.onKeyUp('l', KeyModifierSuper, kBtnL, sink);
  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);

  for (const auto &ev : sink.events) {
    QVERIFY(ev.id != kKeySuper_L);
    QVERIFY((ev.mask & KeyModifierSuper) == 0);
  }
  QCOMPARE(sink.events.size(), static_cast<size_t>(4));
  QCOMPARE(sink.events[0].id, kKeyControl_L);
  QCOMPARE(sink.events[1].id, static_cast<KeyID>('l'));
  QCOMPARE(sink.events[1].mask, KeyModifierControl);
}

void MacShortcutTranslatorTests::nativeWinShortcutsPassThrough()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  translator.onKeyDown('e', KeyModifierSuper, kBtnE, "en", sink);
  translator.onKeyUp('e', KeyModifierSuper, kBtnE, sink);
  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeySuper_L, KeyModifierSuper, kBtnSuperL, 1},
      {RecordedEvent::Type::Down, 'e', KeyModifierSuper, kBtnE, 1},
      {RecordedEvent::Type::Up, 'e', KeyModifierSuper, kBtnE, 1},
      {RecordedEvent::Type::Up, kKeySuper_L, 0, kBtnSuperL, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::ctrlCmdComboPassesThroughAsWin()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeyControl_L, KeyModifierControl, kBtnCtrlL, "en", sink);
  translator.onKeyDown(kKeySuper_L, KeyModifierControl | KeyModifierSuper, kBtnSuperL, "en", sink);
  translator.onKeyDown(kKeyLeft, KeyModifierControl | KeyModifierSuper, 123, "en", sink);
  translator.onKeyUp(kKeyLeft, KeyModifierControl | KeyModifierSuper, 123, sink);
  translator.onKeyUp(kKeySuper_L, KeyModifierControl, kBtnSuperL, sink);
  translator.onKeyUp(kKeyControl_L, 0, kBtnCtrlL, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeyControl_L, KeyModifierControl, kBtnCtrlL, 1},
      {RecordedEvent::Type::Down, kKeySuper_L, KeyModifierControl | KeyModifierSuper, kBtnSuperL, 1},
      {RecordedEvent::Type::Down, kKeyLeft, KeyModifierControl | KeyModifierSuper, 123, 1},
      {RecordedEvent::Type::Up, kKeyLeft, KeyModifierControl | KeyModifierSuper, 123, 1},
      {RecordedEvent::Type::Up, kKeySuper_L, KeyModifierControl, kBtnSuperL, 1},
      {RecordedEvent::Type::Up, kKeyControl_L, 0, kBtnCtrlL, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::rapidChordsAndModeSwitchWithoutReleasingCmd()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  translator.onKeyDown('c', KeyModifierSuper, kBtnC, "en", sink);
  translator.onKeyUp('c', KeyModifierSuper, kBtnC, sink);
  translator.onKeyDown('v', KeyModifierSuper, kBtnV, "en", sink);
  translator.onKeyRepeat('v', KeyModifierSuper, 2, kBtnV, "en", sink);
  translator.onKeyUp('v', KeyModifierSuper, kBtnV, sink);
  translator.onKeyDown('e', KeyModifierSuper, kBtnE, "en", sink);
  translator.onKeyUp('e', KeyModifierSuper, kBtnE, sink);
  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeyControl_L, KeyModifierControl, kBtnSuperL, 1},
      {RecordedEvent::Type::Down, 'c', KeyModifierControl, kBtnC, 1},
      {RecordedEvent::Type::Up, 'c', KeyModifierControl, kBtnC, 1},
      {RecordedEvent::Type::Down, 'v', KeyModifierControl, kBtnV, 1},
      {RecordedEvent::Type::Repeat, 'v', KeyModifierControl, kBtnV, 2},
      {RecordedEvent::Type::Up, 'v', KeyModifierControl, kBtnV, 1},
      {RecordedEvent::Type::Up, kKeyControl_L, 0, kBtnSuperL, 1},
      {RecordedEvent::Type::Down, kKeySuper_L, KeyModifierSuper, kBtnSuperL, 1},
      {RecordedEvent::Type::Down, 'e', KeyModifierSuper, kBtnE, 1},
      {RecordedEvent::Type::Up, 'e', KeyModifierSuper, kBtnE, 1},
      {RecordedEvent::Type::Up, kKeySuper_L, 0, kBtnSuperL, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::cmdClickAndWheelMaterializeCtrl()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  QVERIFY(sink.events.empty());

  translator.onPointerAction(sink);
  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeyControl_L, KeyModifierControl, kBtnSuperL, 1},
      {RecordedEvent::Type::Up, kKeyControl_L, 0, kBtnSuperL, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::releaseCmdBeforeKeyNoStuckKeys()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  translator.onKeyDown('q', KeyModifierSuper, kBtnQ, "en", sink);
  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);
  translator.onKeyUp('q', 0, kBtnQ, sink);

  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Down, kKeyAlt_L, KeyModifierAlt, kBtnSuperL, 1},
      {RecordedEvent::Type::Down, kKeyF4, KeyModifierAlt, kBtnQ, 1},
      {RecordedEvent::Type::Up, kKeyAlt_L, 0, kBtnSuperL, 1},
      {RecordedEvent::Type::Up, kKeyF4, 0, kBtnQ, 1},
  };
  QCOMPARE(sink.events, expected);
}

void MacShortcutTranslatorTests::resetClearsPendingState()
{
  MacShortcutTranslator translator;
  RecordingSink sink;

  translator.onKeyDown(kKeySuper_L, KeyModifierSuper, kBtnSuperL, "en", sink);
  QVERIFY(translator.hasHeldSuper());
  translator.reset();
  QVERIFY(!translator.hasHeldSuper());

  translator.onKeyUp(kKeySuper_L, 0, kBtnSuperL, sink);
  const std::vector<RecordedEvent> expected = {
      {RecordedEvent::Type::Up, kKeySuper_L, 0, kBtnSuperL, 1},
  };
  QCOMPARE(sink.events, expected);
}

QTEST_MAIN(MacShortcutTranslatorTests)
