#pragma once

#include "Render\Camera3d.h"
#include "Player\PlayerManager.h"

class Camera3d;
class CameraController : public Camera3d
{
public:

	Vector4  m_cursorPos;
	Vector4	 m_mousePos;
	Point GetCursorHexPos();

	void SetPositionAndPanTo( Vector4 target );
	void ZoomIn();
	void ZoomOut();

	void HandleInput (ATG::GAMEPAD* pad);
	void HandleInputOther( void );

protected:
	void ConstrainCursor();
};


// Todo: this class has nothing to do with the camera controlller?
struct BobParams
{
	float MinHeight;
	float BobHeight;
	float BobPeriod;
	float SpinPeriod;

	BobParams(): MinHeight(20.0f), BobHeight(60.0f), BobPeriod(1.2f), SpinPeriod(0.6f) { }

	Matrix DoBobbing( Vector4 pos )
	{
		float TwoPi = 2*PI;
		float time = Global.GetTime();
		float bob = MinHeight + BobHeight * (0.5f + 0.5f * (float)Math::Sin(BobPeriod * time * TwoPi));
		float spin = SpinPeriod * time * TwoPi;

		Matrix matrix = Matrix::Identity;
		matrix.SetTranslation( pos + (Vector4::Up * bob));
		Matrix rotation = Matrix::CreateFromAxisAngle(Vector4::Up, spin);
		matrix = rotation * matrix;
		return matrix;
	}
};
