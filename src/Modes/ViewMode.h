#pragma once
#include "GameMode.h"

#ifndef RETAIL_BUILD
// debug object viewer
class ViewMode : public GameMode
{
public:

	ViewMode();
	virtual ~ViewMode();

	DEFINE_CLASS_ID(ViewMode)

	virtual void Begin();
	virtual void End();

	virtual void Update();
	virtual void DrawWorld();
	virtual void DrawFull();

	void UpdateCamera();

private:

	bool m_spin;

	XMMATRIX m_spinMatrix;

	int m_meshIndex;
	int m_animIndex;

	Camera3d m_camera;
};
#endif
