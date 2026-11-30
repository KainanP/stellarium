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

#include "tests/testWideLines.hpp"
#include "StelPainter.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

QTEST_GUILESS_MAIN(TestWideLines)

namespace
{
constexpr float viewportW = 1200;
constexpr float viewportH = 1000;

// Orthographic projection from window pixels to NDC, like the one StelPainter
// uses for already projected (2D) vertex arrays.
Mat4f pixelToNDC()
{
	return Mat4f(2/viewportW, 0, 0, 0,
	             0, 2/viewportH, 0, 0,
	             0, 0, 1, 0,
	             -1, -1, 0, 1);
}

// Builds the wide line triangles for a 2D line strip and returns their vertices in window pixels.
std::vector<Vec2f> wideLineStripPixels(const std::vector<float>& xy, const float lineWidth)
{
	const auto clip = StelPainter::computeWideLineTriangles(xy.data(), 2, int(xy.size()/2), pixelToNDC(),
	                                                        Vec2f(viewportW, viewportH), lineWidth,
	                                                        StelPainter::LineStrip);
	std::vector<Vec2f> px;
	for (const auto& v : clip)
		px.emplace_back((v[0]/v[3]+1)/2*viewportW, (v[1]/v[3]+1)/2*viewportH);
	return px;
}

float distanceToSegment(const Vec2f& p, const Vec2f& a, const Vec2f& b)
{
	const Vec2f ab = b-a;
	const float t = std::clamp(((p-a).dot(ab))/ab.dot(ab), 0.f, 1.f);
	return (p - (a + ab*t)).norm();
}

// Largest distance from any generated vertex to the input polyline
float maxDistanceFromPolyline(const std::vector<Vec2f>& px, const std::vector<float>& xy)
{
	float maxDist = 0;
	for (const auto& p : px)
	{
		float dist = std::numeric_limits<float>::infinity();
		for (size_t n = 0; n+3 < xy.size(); n += 2)
			dist = std::min(dist, distanceToSegment(p, Vec2f(xy[n], xy[n+1]), Vec2f(xy[n+2], xy[n+3])));
		maxDist = std::max(maxDist, dist);
	}
	return maxDist;
}

bool allFinite(const std::vector<Vec2f>& px)
{
	for (const auto& p : px)
		if (!std::isfinite(p[0]) || !std::isfinite(p[1]))
			return false;
	return true;
}

// A miter joint may reach up to miterLimit half-widths from the joint vertex (SVG's default limit is 4).
constexpr float miterLimit = 4;
}

void TestWideLines::testRightAngleJointIsMitered()
{
	const std::vector<float> xy = {100,100, 500,100, 500,500};
	const float width = 10;
	const auto px = wideLineStripPixels(xy, width);
	QVERIFY(allFinite(px));

	// The outer corner of a right angle has to be filled with a sharp miter point
	const Vec2f miterTip(500+width/2, 100-width/2);
	bool found = false;
	for (const auto& p : px)
		found = found || (p-miterTip).norm() < 1e-2f;
	QVERIFY2(found, "Outer corner of a right-angle joint is not mitered");
}

void TestWideLines::testFoldBackStaysNearLine()
{
	// GH #4328: a polyline that almost folds back on itself, like an orbit seen edge-on,
	// used to get a miter spike reaching far beyond the line.
	const std::vector<float> xy = {100,100, 1000,1000, 351,349};
	const float width = 4;
	const auto px = wideLineStripPixels(xy, width);
	QVERIFY(allFinite(px));
	const float maxDist = maxDistanceFromPolyline(px, xy);
	QVERIFY2(maxDist <= miterLimit*width/2 + 1e-2f,
	         qPrintable(QString("Wide line reaches %1 px from the polyline").arg(double(maxDist))));
}

void TestWideLines::testFullReversalStaysNearLine_data()
{
	QTest::addColumn<QVector<float>>("polyline");
	QTest::newRow("diagonal")   << QVector<float>{100,100, 1000,1000, 100,100};
	// Axis-aligned reversals: one component of the line direction is exactly 0,
	// so an unlimited miter extension is (inf, NaN) and its length is NaN.
	QTest::newRow("horizontal") << QVector<float>{100,100, 1000,100, 100,100};
	QTest::newRow("vertical")   << QVector<float>{100,100, 100,900, 100,100};
}

void TestWideLines::testFullReversalStaysNearLine()
{
	QFETCH(QVector<float>, polyline);
	const std::vector<float> xy(polyline.begin(), polyline.end());
	const float width = 4;
	const auto px = wideLineStripPixels(xy, width);
	QVERIFY2(allFinite(px), "Wide line of a reversing polyline has non-finite vertices");
	const float maxDist = maxDistanceFromPolyline(px, xy);
	QVERIFY2(maxDist <= miterLimit*width/2 + 1e-2f,
	         qPrintable(QString("Wide line reaches %1 px from the polyline").arg(double(maxDist))));
}

void TestWideLines::testCollinearSegments()
{
	const std::vector<float> xy = {100,100, 500,100, 900,100};
	const float width = 6;
	const auto px = wideLineStripPixels(xy, width);
	QVERIFY(allFinite(px));
	// A straight line stays a rectangle of the requested width
	for (const auto& p : px)
		QVERIFY(std::abs(std::abs(p[1]-100) - width/2) < 1e-2f);
}
