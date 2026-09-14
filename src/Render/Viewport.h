#pragma once

class Viewport : public D3DVIEWPORT9
{
public:

	D3DRECT GetRect() const
	{
		D3DRECT rect;
		rect.x1 = X;
		rect.x2 = X + Width;
		rect.y1 = Y;
		rect.y2 = Y + Height;
		return rect;
	}

	VECTOR Project(VECTOR worldPosition, XMMATRIX projection, XMMATRIX view, XMMATRIX world) const
	{
		// Todo: z-planes?
		float z1 = 10;
		float z0 = 10000;

		VECTOR screenPos;
		D3DXVec3Project((D3DXVECTOR3*)&screenPos, (D3DXVECTOR3*)&worldPosition, this, &projection, &view, &world);
		return screenPos;
	}
};