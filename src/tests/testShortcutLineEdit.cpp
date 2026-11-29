/*
 * Stellarium
 * Copyright (C) 2026 Stellarium Developers
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Suite 500, Boston, MA  02110-1335, USA.
 */

#include "tests/testShortcutLineEdit.hpp"
#include "ShortcutLineEdit.hpp"

#include <QAction>
#include <QSignalSpy>
#include <QVBoxLayout>
#include <QWidget>

QTEST_MAIN(TestShortcutLineEdit)

// Like StelAction, which puts a QAction with its shortcuts on the main view: a key combination which is
// the shortcut of an action must be recorded by the editor and not trigger the action (GH #1294).
void TestShortcutLineEdit::testRecordsShortcutOfOtherAction()
{
	QWidget window;
	QVBoxLayout layout(&window);
	ShortcutLineEdit* edit = new ShortcutLineEdit(&window);
	layout.addWidget(edit);
	QAction action(&window);
	action.setShortcut(QKeySequence("Alt+C"));
	action.setShortcutContext(Qt::WindowShortcut);
	window.addAction(&action);
	QSignalSpy triggered(&action, &QAction::triggered);
	window.show();
	if (!QTest::qWaitForWindowActive(&window))
		QSKIP("window activation not available on this platform");
	edit->setFocus();
	QVERIFY(edit->hasFocus());

	QTest::keyClick(edit, Qt::Key_C, Qt::AltModifier);
	QCOMPARE(triggered.count(), 0);
	QCOMPARE(edit->getKeySequence(), QKeySequence("Alt+C"));
}

// The first key of an existing multi-key shortcut must not swallow the next key.
void TestShortcutLineEdit::testRecordsMultiKeySequence()
{
	QWidget window;
	QVBoxLayout layout(&window);
	ShortcutLineEdit* edit = new ShortcutLineEdit(&window);
	layout.addWidget(edit);
	QAction action(&window);
	action.setShortcut(QKeySequence("Alt+I, 1"));
	action.setShortcutContext(Qt::WindowShortcut);
	window.addAction(&action);
	QSignalSpy triggered(&action, &QAction::triggered);
	window.show();
	if (!QTest::qWaitForWindowActive(&window))
		QSKIP("window activation not available on this platform");
	edit->setFocus();

	QTest::keyClick(edit, Qt::Key_I, Qt::AltModifier);
	QTest::keyClick(edit, Qt::Key_2);
	QCOMPARE(triggered.count(), 0);
	QCOMPARE(edit->getKeySequence(), QKeySequence("Alt+I, 2"));

	edit->clear();
	QTest::keyClick(edit, Qt::Key_I, Qt::AltModifier);
	QTest::keyClick(edit, Qt::Key_1);
	QCOMPARE(triggered.count(), 0);
	QCOMPARE(edit->getKeySequence(), QKeySequence("Alt+I, 1"));
}
