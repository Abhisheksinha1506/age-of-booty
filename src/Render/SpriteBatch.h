#pragma once

class Viewport;

struct Rectangle
{
	int X,Y,Width,Height;

	Rectangle()
	{
	}
	Rectangle(int xx, int yy, int ww, int hh)
	{
		X = xx;
		Y = yy;
		Width = ww;
		Height = hh;
	}
};

class SpriteBatch
{
public:
	void Shutdown();
	void SetViewport(const Viewport& vport);
	void Begin();
	void End();
	void Draw(D3DTexture* txm, const struct Rectangle & box, D3DCOLOR color);
};
