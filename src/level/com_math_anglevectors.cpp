/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Foobar; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

#define M_PI 3.14159265358979323846f
#include <math.h>

__inline void FastSinCos( const float radians, float *s, float *c ) {
	__asm {
		push eax
		push ecx
		fld radians
		fsincos
		mov ecx, c
		mov eax, s
		fstp dword ptr [ecx]
		fstp dword ptr [eax]
		pop ecx
		pop eax
	}
}


/*
=============
AngleVectors
=============
*/
void AngleVectors(
	const float angles[3], float forward[3], float right[3], float up[3])
{
	float sr, sp, sy, cr, cp, cy;
	float angle;

	angle = angles[1] * (M_PI * 2 / 360);
	sy = sin(angle);
	cy = cos(angle);
	angle = angles[0] * (M_PI * 2 / 360);
	sp = sin(angle);
	cp = cos(angle);
	if (forward)
	{
		forward[0] = cp * cy;
		forward[1] = cp * sy;
		forward[2] = -sp;
	}
	if (right || up)
	{
		angle = angles[2] * (M_PI * 2 / 360);
		sr = sin(angle);
		cr = cos(angle);
		if (right)
		{
			right[0] = (-1 * sr * sp * cy + -1 * cr * -sy);
			right[1] = (-1 * sr * sp * sy + -1 * cr * cy);
			right[2] = -1 * sr * cp;
		}
		if (up)
		{
			up[0] = (cr * sp * cy + -sr * -sy);
			up[1] = (cr * sp * sy + -sr * cy);
			up[2] = cr * cp;
		}
	}
}

/*
Dead-code reconstruction (not original source).
Angle, axis and quaternion conversion routines of this shared math unit.
The level converter calls none of them and the linker discards them, but
their address fixups still size the DLL's relocation table. QuatToAxis,
AxisToSignedAngles, vectosignedangles and vectosignedpitch follow the same
routines in later engine builds of this code base.
*/

/*
=================
AnglesToAxis
=================
*/
void AnglesToAxis(const float angles[3], float axis[3][3])
{
	float sr, sp, sy, cr, cp, cy;
	float angle = angles[1] * (M_PI * 2 / 360);
	sy = sin(angle);
	cy = cos(angle);
	angle = angles[0] * (M_PI * 2 / 360);
	sp = sin(angle);
	cp = cos(angle);
	axis[0][0] = cp * cy;
	axis[0][1] = cp * sy;
	axis[0][2] = -sp;
	angle = angles[2] * (M_PI * 2 / 360);
	sr = sin(angle);
	cr = cos(angle);
	axis[1][0] = cy * (sr * sp) - cr * sy;
	axis[1][1] = (sr * sp) * sy + cr * cy;
	axis[1][2] = sr * cp;
	axis[2][0] = cy * (cr * sp) - (-sy) * sr;
	axis[2][1] = sy * (cr * sp) - cy * sr;
	axis[2][2] = cr * cp;
}

static float Vec4Normalize(float v[4])
{
	float length, ilength;

	length = (float)sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
	if (length > 0.000001f)
	{
		ilength = 1.0f / length;
		v[0] *= ilength;
		v[1] *= ilength;
		v[2] *= ilength;
		v[3] *= ilength;
	}
	return length;
}

/*
=================
AnglesToQuat
=================
*/
void AnglesToQuat(const float angles[3], float quat[4])
{
	float angle;
	float sr, sp, sy, cr, cp, cy;

	angle = angles[1] * (M_PI / 360.0f);
	sy = sin(angle);
	cy = cos(angle);
	angle = angles[0] * (M_PI / 360.0f);
	sp = sin(angle);
	cp = cos(angle);
	angle = angles[2] * (M_PI / 360.0f);
	sr = sin(angle);
	cr = cos(angle);

	quat[0] = sr * cp * cy - cr * sp * sy;
	quat[1] = cr * sp * cy + sr * cp * sy;
	quat[2] = cr * cp * sy - sr * sp * cy;
	quat[3] = cr * cp * cy + sr * sp * sy;
	Vec4Normalize(quat);
}

/*
=================
QuatToAxis
=================
*/
void QuatToAxis(const float quat[4], float axis[3][3])
{
	float xx, xy, xz, xw;
	float yy, yz, yw;
	float zz, zw;
	float ww;
	float magSqr;
	float scale;
	float scaledX, scaledY;

	xx = quat[0] * quat[0];
	yy = quat[1] * quat[1];
	zz = quat[2] * quat[2];
	ww = quat[3] * quat[3];
	magSqr = xx + yy + zz + ww;
	scale = 2.0f / magSqr;
	xx *= scale;
	yy *= scale;
	zz *= scale;
	scaledX = scale * quat[0];
	xy = scaledX * quat[1];
	xz = scaledX * quat[2];
	xw = scaledX * quat[3];
	scaledY = scale * quat[1];
	yz = scaledY * quat[2];
	yw = scaledY * quat[3];
	zw = scale * quat[2] * quat[3];

	axis[0][0] = 1.0f - (yy + zz);
	axis[0][1] = xy + zw;
	axis[0][2] = xz - yw;
	axis[1][0] = xy - zw;
	axis[1][1] = 1.0f - (xx + zz);
	axis[1][2] = yz + xw;
	axis[2][0] = xz + yw;
	axis[2][1] = yz - xw;
	axis[2][2] = 1.0f - (xx + yy);
}

void vectosignedangles(const float vec[3], float angles[3]);
float vectosignedpitch(const float vec[3]);

/*
=================
AxisToSignedAngles
=================
*/
void AxisToSignedAngles(const float axis[3][3], float angles[3])
{
	float right[3];
	float rad;
	float fSin;
	float fCos;
	float temp;
	float pitch;

	vectosignedangles(axis[0], angles);
	right[0] = axis[1][0];
	right[1] = axis[1][1];
	right[2] = axis[1][2];
	rad = -angles[1] * (M_PI * 2 / 360);
	FastSinCos(rad, &fSin, &fCos);
	temp = fCos * right[0] - fSin * right[1];
	right[1] = fSin * right[0] + fCos * right[1];
	rad = -angles[0] * (M_PI * 2 / 360);
	FastSinCos(rad, &fSin, &fCos);
	right[0] = fSin * right[2] + fCos * temp;
	right[2] = fCos * right[2] - fSin * temp;
	pitch = vectosignedpitch(right);
	if (right[1] < 0)
		angles[2] = pitch + (pitch < 0 ? 180 : -180);
	else
		angles[2] = -pitch;
}

/*
=================
vectosignedangles
=================
*/
void vectosignedangles(const float vec[3], float angles[3])
{
	float forward;
	float yaw, pitch;

	if (vec[1] == 0 && vec[0] == 0)
	{
		yaw = 0;
		pitch = -vec[2] >= 0 ? 90 : -90;
	}
	else
	{
		yaw = atan2(vec[1], vec[0]) * 180 / M_PI;
		forward = sqrt(vec[0] * vec[0] + vec[1] * vec[1]);
		pitch = atan2(vec[2], forward) * -180 / M_PI;
	}
	angles[0] = pitch;
	angles[1] = yaw;
	angles[2] = 0;
}

/*
=================
vectosignedpitch
=================
*/
float vectosignedpitch(const float vec[3])
{
	float forward;
	float pitch;

	if (vec[1] == 0 && vec[0] == 0)
	{
		pitch = -vec[2] >= 0 ? 90 : -90;
	}
	else
	{
		forward = sqrt(vec[0] * vec[0] + vec[1] * vec[1]);
		pitch = atan2(vec[2], forward) * -180 / M_PI;
	}
	return pitch;
}
