#pragma once

//-----------------------------------------------------------------------------

struct Plane : D3DXPLANE
{
	Plane()
	{
	}
	Plane(Vector4 p)
	{
		a = p.x;
		b = p.y;
		c = p.z;
		d = p.w;
	}
	float* Pointer()
	{
		return (float*)(*this);
	}
};