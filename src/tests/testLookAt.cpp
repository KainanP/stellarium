/*
 * Stellarium
 * Copyright (C) 2026 KainanP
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

#include "tests/testLookAt.hpp"
#include "StelCore.hpp"

#include <cmath>

QTEST_GUILESS_MAIN(TestLookAt)

namespace
{
bool allFinite(const Mat4d& m)
{
	for (int i=0; i<16; ++i)
		if (!std::isfinite(m[i]))
			return false;
	return true;
}

// The 3x3 part must be a rotation that maps the view direction to -z (into the screen).
void checkLookAt(const Mat4d& m, Vec3d dir, const char* what)
{
	QVERIFY2(allFinite(m), qPrintable(QString("Model view matrix has non-finite entries (%1)").arg(what)));
	const Vec3d row0(m[0], m[4], m[8]), row1(m[1], m[5], m[9]), row2(m[2], m[6], m[10]);
	for (const Vec3d& r : {row0, row1, row2})
		QVERIFY2(std::fabs(r.norm()-1.) < 1e-9, qPrintable(QString("Matrix row is not a unit vector (%1)").arg(what)));
	QVERIFY2(std::fabs(row0.dot(row1)) < 1e-9 && std::fabs(row0.dot(row2)) < 1e-9 && std::fabs(row1.dot(row2)) < 1e-9,
		 qPrintable(QString("Matrix rows are not orthogonal (%1)").arg(what)));
	dir.normalize();
	const Vec3d eye = m*dir;
	QVERIFY2(std::fabs(eye[0]) < 1e-9 && std::fabs(eye[1]) < 1e-9 && std::fabs(eye[2]+1.) < 1e-9,
		 qPrintable(QString("View direction is not mapped to -z (%1)").arg(what)));
}
}

void TestLookAt::testOrdinaryDirection()
{
	const Vec3d dir(1., 0., 0.2), up(0., 0., 1.);
	const Mat4d m = StelCore::lookAtModelView(dir, up);
	checkLookAt(m, dir, "horizon");
	// The up vector must point up on the screen.
	const Vec3d eyeUp = m*up;
	QVERIFY(std::fabs(eyeUp[0]) < 1e-9);
	QVERIFY(eyeUp[1] > 0.);
}

void TestLookAt::testZenithWithZenithUp()
{
	// GH #4953: StelMovementMgr::resetInitViewPos() turns to the zenith before it sets a matching up vector.
	const Vec3d zenith(0., 0., 1.);
	checkLookAt(StelCore::lookAtModelView(zenith, zenith), zenith, "zenith, up=zenith");
}

void TestLookAt::testNadirWithZenithUp()
{
	const Vec3d nadir(0., 0., -1.), zenith(0., 0., 1.);
	checkLookAt(StelCore::lookAtModelView(nadir, zenith), nadir, "nadir, up=zenith");
}

void TestLookAt::testAlmostZenith()
{
	// The direction from the issue's config.ini: close to, but not exactly at the zenith.
	const Vec3d dir(3e-7, -5e-7, 1.), zenith(0., 0., 1.);
	checkLookAt(StelCore::lookAtModelView(dir, zenith), dir, "almost zenith");
}
