/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QTest>

class MacShortcutTranslatorTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void cmdCopyMapsToCtrlCopy();
  void cmdTapOpensStartMenu();
  void ctrlCopyPassesThroughUnchanged();
  void cmdShiftZMapsToCtrlY();
  void cmdShiftSTriggersWinSnippingTool();
  void cmdSMapsToCtrlS();
  void cmdShiftTMapsToCtrlShiftT();
  void cmdQMapsToAltF4();
  void cmdLRemapsWithoutSendingSuper();
  void nativeWinShortcutsPassThrough();
  void ctrlCmdComboPassesThroughAsWin();
  void rapidChordsAndModeSwitchWithoutReleasingCmd();
  void cmdClickAndWheelMaterializeCtrl();
  void releaseCmdBeforeKeyNoStuckKeys();
  void resetClearsPendingState();
};
